# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Pythonized version of MadGraph steering executables
#    written by Zach Marshall <zach.marshall@cern.ch>
#    updates for aMC@NLO by Josh McFayden <mcfayden@cern.ch>
#    updates to LHE handling and SUSY functionality by Emma Kuwertz <ekuwertz@cern.ch>
#  Attempts to remove path-dependence of MadGraph
#  Class-based version of MadGraph Control
#    written by Kael Kemp <kael.kemp@cern.ch>

import os,time,subprocess,glob 
from AthenaCommon import Logging
from AthenaCommon.SystemOfUnits import GeV
from MadGraphControl.MadGraphUtilsHelpers import error_check
from MadGraphControl.MGClassParamHelpers import do_PMG_updates
from MadGraphControl.MadGraphSystematicsUtils import convertSysCalcArguments,get_pdf_and_systematic_settings,parse_systematics_arguments,SYSTEMATICS_WEIGHT_INFO_ALTDYNSCALES,SYSTEMATICS_WEIGHT_INFO,write_systematics_arguments # noqa: F401


mglog = Logging.logging.getLogger('MadGraphUtils')

# Name of python executable
python = 'python'
# Magic name of gridpack directory
MADGRAPH_GRIDPACK_LOCATION = 'madevent'
# Name for the run (since we only have 1, just needs consistency)
MADGRAPH_RUN_NAME = 'run_01'
# For error handling
MADGRAPH_CATCH_ERRORS = True
# PDF setting (legacy module-level setting)
MADGRAPH_PDFSETTING = None

## Options:
# 'madevent_simd' for SIMD (vector) instructions
# 'madevent_gpu' for GPU-based execution
# 'max' to try to auto-detect the best we can do
MADGRAPH_DEVICES = None

class MGControl:

    def __init__(self, process=None, plugin=None, keepJpegs=False, usePMGSettings=False, pdf_setting=None, devices=None, catch_errors=MADGRAPH_CATCH_ERRORS):

        """ Generate a new process in madgraph.
        Pass a process string.
        Optionally request JPEGs to be kept and request for PMG settings to be used in the param card
        Return the name of the process directory.
        """
        self.mglog = Logging.logging.getLogger('MadGraphUtils')        
        self.process = process
        self.plugin = plugin
        self.keepJpegs = keepJpegs
        self.usePMGSettings = usePMGSettings
        self.pdf_setting = MADGRAPH_PDFSETTING if pdf_setting is None else pdf_setting
        self.devices = MADGRAPH_DEVICES if devices is None else devices
        self.catch_errors = MADGRAPH_CATCH_ERRORS if catch_errors is None else catch_errors
        self.run_card_params = []
        self.beamEnergy = 0
        #is_gen_from gridpack
        self.is_gen_from_gridpack = os.access(MADGRAPH_GRIDPACK_LOCATION,os.R_OK)
        
        # Make sure our paths are sorted
        self.MADGRAPH_COMMAND_STACK = []
        self.setup_path_protection()


        # Don't run if generating events from gridpack
        if self.is_gen_from_gridpack:
            self.process_dir = MADGRAPH_GRIDPACK_LOCATION
            #Get Config card
            self.get_config_cardloc()
            self.getConfigFromPath(self.config_path)
            #Get paramCard dictionary set up
            self.paramCard = ParamCard(process_dir = self.process_dir)
            #load up the run card dictionary
            self.getRunCardDict()
            
            return
        else:
            # Actually just sent the process card contents - let's make a card
            card_loc = 'proc_card_mg5.dat'
            mglog.info('Writing process card to '+card_loc)
            a_card = open( card_loc , 'w' )
            for l in process.split('\n'):
                if 'output' not in l:
                    a_card.write(l+'\n')
                else:
                    # Special handling for output line
                    outline = l.strip()
                    if '-nojpeg' not in l and not keepJpegs:
                        # We need to add -nojpeg somehow
                        if '#' in l:
                            outline = outline.split('#')[0]+' -nojpeg #'+outline.split('#')[1]
                        else:
                            outline = outline + ' -nojpeg'
                    # Special handling for devises
                    if self.devices is not None:
                        if self.devices.lower() in ['madevent_simd','madevent_gpu']:
                            outline = 'output '+self.devices.lower()+' '+outline.split('output')[1]
                        elif self.devices.lower() == 'max':
                            self.mglog.warning('Not fully implemented yet; setting avx')
                            outline = 'output madevent_simd '+outline.split('output')[1]
                    a_card.write(outline+'\n')
            a_card.close()

            madpath = os.environ['MADPATH']
        
            # Check if we have a special output directory
            process_dir = ''
            for l in process.split('\n'):
                # Look for an output line
                if 'output' not in l.split('#')[0].split():
                    continue
                # Check how many things before the options start
                tmplist = l.split('#')[0].split(' -')[0]
                # if two things, second is the directory
                if len(tmplist.split())==2:
                    process_dir = tmplist.split()[1]
                    # if three things, third is the directory (second is the format)
                elif len(tmplist.split())==3:
                    process_dir = tmplist.split()[2]
                    # See if we got a directory
                    if ''!=process_dir:
                        mglog.info('Saw that you asked for a special output directory: '+str(process_dir))
                    break

            mglog.info('Started process generation at '+str(time.asctime()))

            plugin_cmd = '--mode='+plugin if plugin is not None else ''


            # Note special handling here to explicitly print the process
            self.MADGRAPH_COMMAND_STACK += ['# All jobs should start in a clean directory']
            self.MADGRAPH_COMMAND_STACK += ['mkdir standalone_test; cd standalone_test']
            self.MADGRAPH_COMMAND_STACK += [' '.join([python,madpath+'/bin/mg5_aMC '+plugin_cmd+' << EOF\n'+process+'\nEOF\n'])]
            generate = subprocess.Popen([python,madpath+'/bin/mg5_aMC',plugin_cmd,card_loc],stdin=subprocess.PIPE,stderr=subprocess.PIPE if MADGRAPH_CATCH_ERRORS else None)
            (out,err) = generate.communicate()
            error_check(err,generate.returncode)

            mglog.info('Finished process generation at '+str(time.asctime()))

            # at this point process_dir is for sure defined - it's equal to '' in the worst case
            if process_dir == '': # no user-defined value, need to find the directory created by MadGraph5
                for adir in sorted(glob.glob( os.getcwd()+'/*PROC*' ),reverse=True):
                    if os.access('%s/SubProcesses/subproc.mg'%adir,os.R_OK):
                        if process_dir=='':
                            process_dir = adir
                        else:
                            mglog.warning('Additional possible process directory, '+adir+' found. Had '+process_dir)
                            mglog.warning('Likely this is because you did not run from a clean directory, and this may cause errors later.')
            else: # user-defined directory
                if not os.access('%s/SubProcesses/subproc.mg'%process_dir,os.R_OK):
                    raise RuntimeError('No diagrams for this process in user-define dir='+str(process_dir))
            if process_dir=='':
                raise RuntimeError('No diagrams for this process from list: '+str(sorted(glob.glob(os.getcwd()+'/*PROC*'),reverse=True)))

        self.process_dir = process_dir
        self.get_config_cardloc()
        self.getConfigFromPath(self.config_path)

        #load up the run card dictionary
        self.getRunCardDict()

        # Initialise ParamCard class
        self.paramCard = ParamCard(process_dir = self.process_dir)

        # If requested, apply PMG default settings
        if usePMGSettings:
            do_PMG_updates(self.paramCard)
            
        if not self.isNLO: 
            mglog.info('Setting default sde_strategy to old default (1)')
            self.runCardDict['sde_strategy'] = 1

        #tell MadGraph not to bother trying to create popup windows since this is running in a CLI, this will save ~50 seconds every time MadGraph is called.
        self.configCardDict.update({'notification_center':'False'})

        # Add some custom settings based on the device requests
        if self.devices is not None:
            if self.devices.lower()=='madevent_simd':
                self.runCardDict['cudacpp_backend'] = 'cppauto'
            elif self.devices.lower()=='madevent_gpu':
                self.runCardDict['cudacpp_backend'] = 'cuda'
                # In case we have "too new" a gcc version for the nvcc version on the node, which should be ok
                # This patch should be temporary, but is fine while we are validating things at least
                os.environ['ALLOW_UNSUPPORTED_COMPILER_IN_CUDA'] = 'Y'
            elif self.devices.lower() == 'max':
                self.mglog.warning('Not fully implemented yet; setting avx')
                self.runCardDict['cudacpp_backend'] = 'cppauto'

        # Make sure we store the resultant directory
        self.MADGRAPH_COMMAND_STACK += ['export MGaMC_PROCESS_DIR='+os.path.basename(self.process_dir)]



    def setup_path_protection(self):
        # Addition for models directory

        if 'PYTHONPATH' in os.environ:
            if not any( [('Generators/madgraph/models' in x) for x in os.environ['PYTHONPATH'].split(':') ]):
                os.environ['PYTHONPATH'] += ':/cvmfs/atlas.cern.ch/repo/sw/Generators/madgraph/models/latest'
                self.MADGRAPH_COMMAND_STACK += ['export PYTHONPATH=${PYTHONPATH}:/cvmfs/atlas.cern.ch/repo/sw/Generators/madgraph/models/latest']
        # Make sure that gfortran doesn't write to somewhere it shouldn't
        if 'GFORTRAN_TMPDIR' in os.environ:
            return
        if 'TMPDIR' in os.environ:
            os.environ['GFORTRAN_TMPDIR']=os.environ['TMPDIR']
            self.MADGRAPH_COMMAND_STACK += ['export GFORTRAN_TMPDIR=${TMPDIR}']
            return
        if 'TMP' in os.environ:
            os.environ['GFORTRAN_TMPDIR']=os.environ['TMP']
            self.MADGRAPH_COMMAND_STACK += ['export GFORTRAN_TMPDIR=${TMP}']
        
    def getRunCardDict(self,lowercase=False):
        """Builds a dictionary from the run card.
        This function takes in the card location and saves the contents as a dictionary object in the MGControl class.
        """
        run_card = self.process_dir + '/Cards/run_card.dat'
        
        if os.access(run_card,os.R_OK):
            mglog.info('Copying default run_card.dat from '+str(run_card))
        else:
            run_card = self.process_dir+'/Cards/run_card_default.dat'
            if os.access(run_card,os.R_OK):
                 mglog.info('Copying default run_card.dat from '+str(run_card))
            else:
                raise RuntimeError('Cannot find default run_card.dat or run_card_default.dat! I was looking here: %s'%run_card)
                       
        card = open(run_card)
        self.runCardDict = {} # Define the dictionary object
        for line in iter(card):
            if not line.strip().startswith('#'): # Ignores line commented out
                command = line.split('!', 1)[0]
                if '=' in command:
                    setting = command.split('=')[-1].strip() #saves the setting
                    value = '='.join(command.split('=')[:-1]).strip() #saves the value associated with the setting
                    if lowercase:
                        value = value.lower()
                        setting = setting.lower()
                    self.runCardDict[setting] = value #adds setting and value to the dictionary
        card.close()


    def get_config_cardloc(self):
        """Gets the config card location and determines if the process is LO or NLO
        This function takes in the process diectory as an input and uses it to find the configuration.
        Using the path to the config path, we can determine if the process will require a LO or NLO configuration.
        """
        self.isNLO = None
        #Defining the possible config paths 
        lo_config_card = self.process_dir+'/Cards/me5_configuration.txt'
        nlo_config_card = self.process_dir+'/Cards/amcatnlo_configuration.txt'

        if os.access(lo_config_card,os.R_OK) and not os.access(nlo_config_card,os.R_OK): #Process is LO
            self.config_path = lo_config_card 
            self.isNLO = False
        elif os.access(nlo_config_card,os.R_OK) and not os.access(lo_config_card,os.R_OK): #Process is NLO 
            self.config_path = nlo_config_card 
            self.isNLO = True
        elif os.access(nlo_config_card,os.R_OK) and os.access(lo_config_card,os.R_OK): #Process has two config cards
            mglog.error('Found both types of config card in '+str(self.process_dir))
            raise RuntimeError('Unable to locate configuration card')
        else: # No config Card
            mglog.error('No config card in '+str(self.process_dir))
            raise RuntimeError('Unable to locate configuration card')

        
    def getConfigFromPath(self, card_loc, lowercase=False):
        """Builds a dictionary from the config card.
        This function creates a dictionary object configCardDict from the config card.
        Using the config card location, we copy over th settings to the dictionary.
        Note: This function is works in the same way as self.getRunCardDict() however with small changes based on how the card is written.
        """
        #define the configCardDict object
        self.configCardDict = self.parseConfigCard(card_loc, lowercase=lowercase)
        # Remember the card as it was read: write_configCard rebuilds the card from configCardDict,
        # so it uses this to warn about settings that were edited on disk in the meantime
        self.configCardAsRead = dict(self.configCardDict)
        self.configCardLowercase = lowercase

    @staticmethod
    def parseConfigCard(card_loc, lowercase=False):
        """Return the settings of a config card as a dictionary {setting: value}."""
        settings = {}
        with open(card_loc) as card:
            for line in card:
                if not line.strip().startswith('#'): # Ignore lines that are commented out
                    command = line.split('!', 1)[0]
                    if '=' in command:
                        # Here is where we differ from self.getRunCardDict(), the config card has the setting to the left of the '=' and value to the right
                        value = command.split('=')[-1].strip()
                        setting = '='.join(command.split('=')[:-1]).strip()

                        if lowercase:
                            value = value.lower()
                            setting = setting.lower()
                        settings[setting] = value
        return settings

    def warn_configCard_edits(self):
        """Warn about config card settings that were changed on disk after the card was read.
        write_configCard rebuilds the card from configCardDict, so such edits are lost.
        Returns the list of affected settings.
        """
        if not hasattr(self, 'configCardAsRead') or not os.access(self.config_path, os.R_OK):
            return []
        lost = []
        on_disk = self.parseConfigCard(self.config_path, lowercase=getattr(self, 'configCardLowercase', False))
        for setting in list(on_disk) + [s for s in self.configCardAsRead if s not in on_disk]:
            value = on_disk.get(setting) # None: removed or commented out on disk
            if self.configCardAsRead.get(setting) == value:
                continue # not changed on disk
            planned = self.configCardDict.get(setting)
            if planned is not None:
                planned = str(planned).lower() if getattr(self, 'configCardLowercase', False) else str(planned)
            if planned == value:
                continue # the dictionary has the same value (or also no value)
            lost.append(setting)
            if value is None:
                what = 'was removed on disk'
            else:
                what = 'was changed on disk to "'+value+'"'
            if planned is None:
                result = 'it will be dropped'
            else:
                result = 'it will be written as "'+str(planned)+'"'
            mglog.warning('Config card setting "'+setting+'" '+what+' after the card was read; '+result+'.'
                          ' Use modify_config_card(settings={...}) to change config card settings.')
        return lost


    def get_runArgs_info(self,runArgs):
        """This function gets the beam energy and random seed from the runArguments 
        """
        
        if runArgs is None:
            raise RuntimeError('runArgs must be provided!')
        #Get Beam Energy
        if hasattr(runArgs,'ecmEnergy'):
            self.beamEnergy = runArgs.ecmEnergy / 2.
        else:
            raise RuntimeError("No center of mass energy found in runArgs.")
        #Get random seed
        if hasattr(runArgs,'randomSeed'):
            self.random_seed = runArgs.randomSeed
        else:
            raise RuntimeError("No random seed found in runArgs.")


    def get_flags_info(self, flags):
        """This function gets the beam energy and random seed from the configuration flags."""
        if flags is None:
            raise RuntimeError('flags must be provided!')

        # Beam energy is stored in Athena units (MeV). Convert back to GeV for MadGraph run cards.
        try:
            self.beamEnergy = float(flags.Beam.Energy) / GeV
        except AttributeError as e:
            raise RuntimeError("No beam energy found in flags (expected flags.Beam.Energy).") from e

        try:
            self.random_seed = flags.Random.SeedOffset
        except AttributeError as e:
            raise RuntimeError("No random seed found in flags (expected flags.Random.SeedOffset).") from e


    def _add_seed_and_beam_settings(self):
        """Add seed and beam settings to runCardDict."""
        # Overwrite the run-card default seed with transform seed
        self.runCardDict['iseed'] = self.random_seed
        if not self.isNLO:
            self.runCardDict['python_seed'] = self.random_seed
        if 'beamenergy' in self.runCardDict: #if the beam energy is defined in self.runCardDict
            raise RuntimeError('Do not set beamenergy in the run card. Use flags (or runArgs during migration) instead.')

        if 'ebeam1' not in self.runCardDict or self.beamEnergy != self.runCardDict['ebeam1']: # if there is no setting 'ebeam1' in self.runCardDict
            self.runCardDict['ebeam1'] = self.beamEnergy
        if 'ebeam2' not in self.runCardDict or self.beamEnergy != self.runCardDict['ebeam2']: #if there is no setting 'ebeam2' in self.runCardDict
            self.runCardDict['ebeam2'] = self.beamEnergy

        
    def add_runArgs(self, runArgs=None):
        """This function adds run arguments to the self.runCardDict.
        If the runArgs argument is left blank, the function will get the runArgs information before adding to the dictionary
        """
        if runArgs is not None:
            self.get_runArgs_info(runArgs) # Use get_runArgs_info function to retrieve runArgs

        self._add_seed_and_beam_settings()


    def add_flags(self, flags=None):
        """This function adds flag-derived seed and beam settings to self.runCardDict."""
        if flags is not None:
            self.get_flags_info(flags)

        self._add_seed_and_beam_settings()


    def write_runCard(self, runArgs=None, flags=None):
        """Build a new run_card.dat from a run card dictionary.
        This function can get a fresh run card from the runCardDict object.
        Before writing the dictionary to the run card, we require to check a few things first
        """

        # Get seed and beam information from either runArgs or flags.
        if flags is not None:
            if runArgs is not None:
                mglog.warning('Both runArgs and flags were provided to write_runCard. Using flags.')
            self.add_flags(flags)
        else:
            self.add_runArgs(runArgs)

        # Make sure that nevents is integer
        if 'nevents' in self.runCardDict:
            self.runCardDict['nevents'] = int(self.runCardDict['nevents'])

        # Normalise custom_fcts early so the rewritten run_card uses the full path
        if 'custom_fcts' in self.runCardDict and self.runCardDict['custom_fcts']:
            raw_name = str(self.runCardDict['custom_fcts']).split()[0]
            # Determine jobConfig directory
            cfgdir = None
            if flags is not None and hasattr(flags, 'Generator') and hasattr(flags.Generator, 'jobConfig') and flags.Generator.jobConfig:
                cfgdir = flags.Generator.jobConfig[0] if isinstance(flags.Generator.jobConfig, (list, tuple)) else flags.Generator.jobConfig
            elif runArgs is not None and hasattr(runArgs, 'jobConfig'):
                cfgdir = runArgs.jobConfig[0] if isinstance(runArgs.jobConfig, (list, tuple)) else runArgs.jobConfig
            elif flags is not None and 'JOBOPTSEARCHPATH' in os.environ:
                cfgdir = os.environ['JOBOPTSEARCHPATH'].split(':')[0]

            if cfgdir:
                # Build full path and make absolute
                full_path = os.path.join(cfgdir, raw_name)
                self.runCardDict['custom_fcts'] = os.path.abspath(full_path)
                mglog.info(f"Using custom function(s), specified in custom_fcts with path: {self.runCardDict['custom_fcts']}")
            else:
                # For internal tests, where jobConfig is not set
                self.runCardDict['custom_fcts'] = os.path.abspath(raw_name)

        # to avoid writing over the old run card, we rename the old card
        runCard_old = self.process_dir+'/Cards/run_card.dat.old_to_be_deleted'
        os.rename(self.process_dir+'/Cards/run_card.dat', runCard_old)

        listSettings = []

        # Read in old run card, we want to copy over the comments
        # Then create a new run card in the same location as the old card
        with open(runCard_old) as oldCard, open(self.process_dir+'/Cards/run_card.dat', 'w') as newCard:
            for line in iter(oldCard):
                #if the line starts with a '#' (ie. is a comment) copy it straight over
                if line.strip().startswith('#'):
                    newCard.write(line)
                else: #if not we want to grab the comment after the '!' as well as the associated command (before '!')
                    command= line.split('!',1)[0]
                    if len(line.split('!',1)) > 1:
                        comment= line.split('!',1)[1]
                    else:
                        comment = '\n'
                    if '=' in command:
                        setting = command.split('=')[-1].strip()
                        # Check if the setting is in the dictionary and then print with the comment and the updated value
                        if setting in self.runCardDict:
                            newCard.write( ' '+str(self.runCardDict[setting])+'   = '+str(setting)+' ! '+ comment)
                            listSettings.append(str(setting))
                        else:
                            raise RuntimeError('Could not find '+str(setting)+' in the Run Card Dictionary!')
                    else:
                        newCard.write(line)
            # Add a commented region
            newCard.write("""#***********************************************************************
# Any Additional settings can be added here                            *
#***********************************************************************
""")

            #check that all settings have been writen
            for setting in self.runCardDict:
                if setting not in listSettings:
                    newCard.write( ' '+str(self.runCardDict[setting])+'   = '+str(setting)+'\n')

        # Check whether mcatnlo_delta is applied to setup pythia8 path
        if 'mcatnlo_delta' in self.runCardDict:	    
            if self.runCardDict['mcatnlo_delta'] == 'True':
                self.configCardDict['pythia8_path'] = os.getenv("PY8PATH")
                # TODO: this will require our writing out the config card again

        # Tidy up after ourselves
        mglog.info('Finished writing to run card.')
        os.unlink(runCard_old) # delete old backup
            
    def write_configCard(self):
        """Build a new configuration from a config card dictionary.
        This function can get a fresh runcard from the configCardDict object.
        This function behaves similaraly to self.write_runCard()
        """
        mglog.info('Writing config card in '+self.process_dir)

        # Direct edits of the card on disk are lost below: say so
        self.warn_configCard_edits()

        #change name of old config card to avoid writing over
        config_pathOLD = self.config_path+'.old_to_be_deleted'
        os.rename(self.config_path, config_pathOLD) # change name of original card

        # create new config card
        newCard = open(self.config_path, 'w')
        for setting in self.configCardDict:
            if self.configCardDict[setting] is None: # ignore empty settings
                continue
            mglog.info('Writing option '+setting+' to the config card.  Adding a setting to '+str(self.configCardDict[setting]))
            newCard.write(' '+str(setting)+' = '+str(self.configCardDict[setting])+'\n') #writing config card in the format setting = value

        # close file
        newCard.close()

        mglog.info('Finished writing to config card.')

        os.unlink(config_pathOLD) # delete old file
        # The card on disk now matches configCardDict: remember it as it reads back
        self.configCardAsRead = self.parseConfigCard(self.config_path, lowercase=getattr(self, 'configCardLowercase', False))



    def compare_runCardCasing(self):
        """This function checks that the casing in the run card dictionary is the same as the default run card.
        It checks if the default setting appears, with the correct casing, in the updated card
        If it isn't in the run card, if then checks if the default setting (in lower case) appears in the lowered (updated) card
        Assuming that any inconsistencies have just lowered the casing of the setting, the function then attempts to resolve the inconsistency
        """
        # Put the run card aside for the moment
        temp_run_card = self.runCardDict
        # Make a list with all lower case settings
        lower_card = [key.lower() for key in self.runCardDict]

        # Get the default run card to compare to
        self.getRunCardDict()

        #check for all the default settings in the default run card
        for default_setting in self.runCardDict:
            #if the default setting appears in the updated run card (with the same casing), we skip
            if default_setting in temp_run_card:
                continue
            elif default_setting.lower() in lower_card: # If the default setting isn't in the updated run card but is in the lower case dictionary
                mglog.warning(f"The casing in the run card seems to be wrong for {default_setting}. We will try fix this now.")

                try: #want to try fixing this so we will assume that the settings has accidently been made lower-case
                    temp_run_card[default_setting] = temp_run_card[default_setting.lower()]
                    temp_run_card.pop(default_setting.lower())
                except KeyError: #if that doesn't work we raise an error
                    self.runCardDict = temp_run_card #(just to make it easier to find the updated run card
                    raise RuntimeError("Run Card Dictionary casing is inconsistent")
            else:
                continue
        # finally, lets put the run card back
        self.runCardDict = temp_run_card
        mglog.info('Run card casing looks good!')
                
    def run_card_consistency_check(self):
        """Checks the consistency of runCardDict.
        This function should be called before writing runCardDict to disk to ensure that the run card is consistent and has appropriate settings.
        """
        self.compare_runCardCasing()
        
        # We should always use event_norm = average [AGENE-1725] otherwise Pythia cross sections are wrong
        # Modification: average or bias is ok; sum is incorrect. Change the test to set sum to average
        if self.runCardDict.get('event_norm',None) =='sum':
            self.runCardDict['event_norm'] = 'average'
            mglog.warning("setting event_norm to average, there is basically no use case where event_norm=sum is a good idea")

        if not self.isNLO:
            #Check CKKW-L setting
            if 'ktdurham' in self.runCardDict and float(self.runCardDict['ktdurham']) > 0 and int(self.runCardDict['ickkw']) != 0:
                log='Bad combination of settings for CKKW-L merging! ktdurham=%s and ickkw=%s.'%(self.runCardDict['ktdurham'],self.runCardDict['ickkw'])
                mglog.error(log)
                raise RuntimeError(log)

            # Check if user is trying to use deprecated syscalc arguments with the other systematics script
            if 'systematics_program' not in self.runCardDict or self.runCardDict['systematics_program']=='systematics': #if systematics are not set
                syscalc_settings = ['sys_pdf', 'sys_scalefact', 'sys_alpsfact', 'sys_matchscale']
                found_syscalc_setting = False
                for s in syscalc_settings:
                    if s in self.runCardDict: #searches for the systematic setting in the runCard
                        mglog.warning('Using syscalc setting '+s+' with new systematics script. Systematics script is default from 2.6.2 and steered differently (https://cp3.irmp.ucl.ac.be/projects/madgraph/wiki/Systematics#Systematicspythonmodule)')
                        found_syscalc_setting = True
                if found_syscalc_setting: #if a systematic setting was found
                    syst_arguments = convertSysCalcArguments(self.runCardDict)
                    mglog.info('Converted syscalc arguments to systematics arguments: '+syst_arguments)
                    syst_settings_update = {'systematics_arguments':syst_arguments} # save the system arguments to a dictionary
                    for s in syscalc_settings:
                        syst_settings_update[s] = None
                        self.runCardDict.update(syst_settings_update) #update the systematic settings

        # Check pdf and systematics
        mglog.info('Checking PDF and systematics settings')
        if not self.base_fragment_setup_check(self.pdf_setting,self.runCardDict,self.isNLO): #if the base fragment has not been setup
            # still need to set pdf and systematics
            syst_settings = get_pdf_and_systematic_settings(self.pdf_setting,self.isNLO) # get the pdf and systemetatic settings as a dictionary
            self.runCardDict.update(syst_settings) # update the settings in self.runCardDict

        if 'systematics_arguments' in self.runCardDict:# if there are systematics set in the dictionary
            systematics_arguments = parse_systematics_arguments(self.runCardDict['systematics_arguments'])
            if 'weight_info' not in systematics_arguments: #if there is no event weighting information in the system arguments
                mglog.info('Enforcing systematic weight name convention')
                dyn = None
                if '--dyn' in systematics_arguments or ' dyn' in systematics_arguments: #check if dynamics are set in the system arguments and sets dyn to that value.
                    if '--dyn' in systematics_arguments:
                        dyn = systematics_arguments.split('--dyn')[1]
                    if ' dyn' in systematics_arguments:
                        dyn = systematics_arguments.split(' dyn')[1]
                    dyn = dyn.replace('\'',' ').replace('=',' ').split()[0]
                if dyn is not None and len(dyn.split(','))>1: #if there are dynamics defined, set event weights to acordingly
                    systematics_arguments['weight_info'] = SYSTEMATICS_WEIGHT_INFO_ALTDYNSCALES
                else:
                    systematics_arguments['weight_info'] = SYSTEMATICS_WEIGHT_INFO
                self.runCardDict['systematics_arguments'] = write_systematics_arguments(systematics_arguments)
        # If the rocess is LO, we want to set a 'python_seed' in self.runCarDict
        if not self.isNLO:
            if 'python_seed' not in self.runCardDict:
                mglog.warning('No python seed set in run_card -- adding one with same value as iseed')
                self.runCardDict['python_seed'] = self.runCardDict['iseed'] # if there is no python_seed defined, set it to the same value as 'iseed'


        # consistency check of 4/5 flavour shceme settings
        FS_updates={}
        proton_5flav = False
        jet_5flav = False
        with open(self.process_dir+'/Cards/proc_card_mg5.dat', 'r') as file: # This will be updated at a later point when we have added a proc_card_mg5.dat dictionary
            content = file.readlines()
            #we want to read int he proc_card to determine if it is a 4 or 5 flavour scheme
            for rawline in content:
                line = rawline.split('#')[0] #ignore commented lines
                if line.startswith("define p"): # if we define the quarks in a proton
                    if ('b' in line.split() and 'b~' in line.split()) or ('5' in line.split() and '-5' in line.split()):
                        #if there a b and anti b-quarks defined with p we set proton 5flavour scheme to be true
                        proton_5flav = True
                    if 'j' in line.split() and jet_5flav: #if jet is defined in the proton, set proton 5 flavour to be true
                        proton_5flav = True
                if line.startswith("define j"): # if we are defining jets
                    if ('b' in line.split() and 'b~' in line.split()) or ('5' in line.split() and '-5' in line.split()):
                        # if b and anti b-quarks are defined in jets, set jet 5 flavour scheme to be true.
                        jet_5flav = True
                    if 'p' in line.split() and proton_5flav: # if p is defined in jets and proton has been set to 5 flavour scheme then jet_5flav = True
                        jet_5flav = True
            if proton_5flav or jet_5flav: #If either of the proton or jet have been set to the 5 flavour scheme, set asrwgtflavour dictionary entry to 5
                FS_updates['asrwgtflavor'] = 5
                # Before continuing, we must ensure that both proton and jet have the same colour scheme. If they are inconsistent, we assume 5 flavour scheme. 
                if not proton_5flav:
                    mglog.warning('Found 5-flavour jets but 4-flavour proton. This is inconsistent - please pick one.')
                    mglog.warning('Will proceed assuming 5-flavour scheme.')
                if not jet_5flav:
                    mglog.warning('Found 5-flavour protons but 4-flavour jets. This is inconsistent - please pick one.')
                    mglog.warning('Will proceed assuming 5-flavour scheme.')
            else: # otherwise set to 4 flavour scheme
                FS_updates['asrwgtflavor'] = 4

            if len(FS_updates)==0: #if we cannot determine the flavour scheme
                mglog.warning(f'Could not identify 4- or 5-flavor scheme from process card {self.process_dir}/Cards/proc_card_mg5.dat')

            #check if there is a setting in self.runCardDict for flavour scheme
            if 'asrwgtflavor' in self.runCardDict or 'maxjetflavor' in self.runCardDict or 'pdgs_for_merging_cut' in self.runCardDict:
                if FS_updates['asrwgtflavor'] == 5:
                    # Process card says we are in the five-flavor scheme
                    if ('asrwgtflavor' in self.runCardDict and int(self.runCardDict['asrwgtflavor']) != 5) or ('maxjetflavor' in self.runCardDict and int(self.runCardDict['maxjetflavor']) != 5) or ('pdgs_for_merging_cut' in self.runCardDict and '5' not in self.runCardDict['pdgs_for_merging_cut']):
                        # Inconsistent setting detected; warn the users and correct the settings
                        mglog.warning('b and b~ included in p and j for 5-flavor scheme but run card settings are inconsistent; adjusting run card')
                        run_card_updates = {'asrwgtflavor': 5, 'maxjetflavor': 5, 'pdgs_for_merging_cut': '1, 2, 3, 4, 5, 21'}
                        #If there is an inconsistency, update to be consistent with Process card
                        self.runCardDict.update( run_card_updates )
                        self.paramCard.modify_paramCardDict(params={'MASS': {'5': '0.000000e+00'}})
                    else:
                        mglog.debug('Consistent 5-flavor scheme setup detected.')

                if FS_updates['asrwgtflavor'] == 4:
                    # Process card says we are in the four-flavor scheme
                    if ('asrwgtflavor' in self.runCardDict and int(self.runCardDict['asrwgtflavor']) != 4) or ('maxjetflavor' in self.runCardDict and int(self.runCardDict['maxjetflavor']) != 4) or ('pdgs_for_merging_cut' in self.runCardDict and '5' in self.runCardDict['pdgs_for_merging_cut']):
                        # Inconsistent setting detected; warn the users and correct the settings
                        mglog.warning('b and b~ not included in p and j (4-flavor scheme) but run card settings are inconsistent; adjusting run card')
                        run_card_updates = {'asrwgtflavor': 4, 'maxjetflavor': 4, 'pdgs_for_merging_cut': '1, 2, 3, 4, 21'}
                        #update cards to be consistent with Process Card
                        self.runCardDict.update( run_card_updates )
                        self.paramCard.modify_paramCardDict(params={'MASS': {'5': '4.700000e+00'}})
                    else:
                        mglog.debug('Consistent 4-flavor scheme setup detected.')
            else:
                # Flavor scheme setup is missing, adding by hand
                if FS_updates['asrwgtflavor'] == 4:
                    # Warn the users and add the settings according to process card
                    mglog.warning('Flavor scheme setup is missing, adding by hand according to process card - b and b~ not included in p and j, 4-flavor scheme setup will be used; adjusting run card.')
                    if self.isNLO:
                        run_card_updates = {'maxjetflavor': 4}
                    else:
                        run_card_updates = {'asrwgtflavor': 4, 'maxjetflavor': 4, 'pdgs_for_merging_cut': '1, 2, 3, 4, 21'}

                    self.runCardDict.update( run_card_updates )
                    self.paramCard.modify_paramCardDict(params={'MASS': {'5': '4.700000e+00'}})
                elif FS_updates['asrwgtflavor'] == 5:
                    mglog.warning('Flavor scheme setup is missing, adding by hand according to process card - b and b~ included in p and j, 5-flavor scheme setup will be used; adjusting run card.')
                    if self.isNLO:
                        run_card_updates = {'maxjetflavor': 5}
                    else:
                        run_card_updates = {'asrwgtflavor': 5, 'maxjetflavor': 5, 'pdgs_for_merging_cut': '1, 2, 3, 4, 5, 21'}

                            
                    self.runCardDict.update( run_card_updates )
                    self.paramCard.modify_paramCardDict(params={'MASS': {'5': '0.000000e+00'}})

        # Check scale consistency
        if '91.188' not in self.runCardDict.get('scale','91.188') and self.runCardDict.get('fixed_ren_scale','f').lower() in ['f','false']:
            mglog.error('Seems you set "scale" in the run card without setting "fixed_ren_scale" to True. Not sure what to do here, throwing an error.')
            raise ValueError("Renormalization scale setting incorrect")
        if ('91.188' not in self.runCardDict.get('dsqrt_q2fact1','91.188') or '91.188' not in self.runCardDict.get('dsqrt_q2fact2','91.188')) \
           and self.runCardDict.get('fixed_fac_scale','f').lower() in ['f','false']:
            mglog.error('Seems you set "dsqrt_q2fact1" or "dsqrt_q2fact2" in the run card without setting "fixed_fac_scale" to True. Not sure what to do here, throwing an error.')
            raise ValueError("Factorization scale setting incorrect")

        mglog.info('Finished checking run card - All OK!')


    #==================================================================================
    # check whether a configuration is in agreement with base fragment
    # true if nothing needs to be done
    # false if still needs setup
    # error if inconsistent config
    def base_fragment_setup_check(self,the_base_fragment,extras,isNLO):
        # no include: allow it (with warning), as long as lhapdf is used
        # if not (e.g. because no choice was made and the internal pdf ise used): error
        if the_base_fragment is None:
            mglog.warning('!!! No pdf base fragment was included in your job options. PDFs should be set with an include file. You might be unable to follow the PDF4LHC uncertainty prescription. Let\'s hope you know what you doing !!!')
            if not extras.get('pdlabel', None) == 'lhapdf'  or 'lhaid' not in extras:
                mglog.error('!!! No pdf base fragment was included in your job options and you did not specify a LHAPDF yourself')
                raise RuntimeError('No pdf base fragment was included in your job options and you did not specify a LHAPDF yourself')
            return True
        else:
            # if setting is already exactly as it should be -- great!
            correct_settings=get_pdf_and_systematic_settings(the_base_fragment,isNLO)
        
            allgood=True
            for s in correct_settings:
                if s is None and s in extras:
                    allgood=False
                    break
                if s not in extras or extras[s]!=correct_settings[s]:
                    allgood=False
                    break
            if allgood:
                return True
        # no error but also nothing set
        return False


    def getCA(self, flags=None):
        """Boilerplate code that returns a bare CA fragment.
        To be used in MadGraphConfig.py"""
        from AthenaConfiguration.ComponentAccumulator import ComponentAccumulator
        from GeneratorConfig.Sequences import EvgenSequence, EvgenSequenceFactory

        ca = ComponentAccumulator(EvgenSequenceFactory(EvgenSequence.Generator))
        
        return ca



class ParamCard:
    def __init__(self, param_card_input=None, param_card_backup=None, process_dir=MADGRAPH_GRIDPACK_LOCATION,output_location=None):

        if param_card_input is None:
            self.paramCard_loc = process_dir+'/Cards/param_card.dat'
        else:
            self.paramCard_loc = param_card_input



        self.paramCard_default_loc = param_card_backup
        self.output_location = output_location
        self.process_dir = process_dir

        #read in the paramCard and store as a dictionary
        self.read_paramCard()

    @staticmethod
    def _block_name(line):
        # Comments and scale qualifiers are not part of the block name.
        # QNUMBERS blocks must remain distinct for each particle.
        fields = line.partition('#')[0].split()
        if fields[1].lower() == 'qnumbers':
            return ' '.join(fields[1:3])
        return fields[1]

    def read_paramCard(self):
        if os.access(self.paramCard_loc, os.R_OK):
            param_card = self.paramCard_loc
        elif self.paramCard_default_loc is not None and os.access(self.paramCard_default_loc, os.R_OK):
            param_card = self.paramCard_default_loc
        else:
            raise RuntimeError('Cannot find param_card.dat or param_card_default.dat! I was looking here: %s' % self.paramCard_loc)

        mglog.info('Copying default param card from ' + str(param_card))
        self.paramCardDict = {}
        name = None
        with open(param_card) as card:
            for line in card:
                data, separator, comment = line.strip().partition('#')
                columns = data.split()
                if not columns:
                    continue
                if columns[0].lower() == 'block':
                    name = self._block_name(line)
                    self.paramCardDict[name] = {}
                elif columns[0].lower() == 'decay':
                    # Branching ratios belong to the decay, never to the
                    # preceding ordinary block (often YUKAWA).
                    name = None
                elif name is not None and len(columns) >= 2:
                    key, value = ' '.join(columns[:-1]), columns[-1]
                    if separator:
                        value += ' # ' + comment.strip() + ' '
                    self.paramCardDict[name][key] = value

        self.read_decayParams(cardloc=param_card)
        mglog.info('Successfully read param_card.dat as a dictionary paramCardDict')

    def read_decayParams(self, cardloc=None):
        """Read each width together with its branching-ratio table."""
        if cardloc is None:
            if os.access(self.paramCard_loc, os.R_OK):
                cardloc = self.paramCard_loc
            elif self.paramCard_default_loc is not None and os.access(self.paramCard_default_loc, os.R_OK):
                cardloc = self.paramCard_default_loc
            else:
                raise RuntimeError('Cannot find parameter card for reading DECAY parameters: %s' % self.paramCard_loc)

        decays = {}
        key = None
        with open(cardloc) as card:
            for line in card:
                stripped = line.strip()
                columns = stripped.partition('#')[0].split()
                if not columns:
                    continue
                if columns[0].lower() == 'decay':
                    key = columns[1]
                    decays[key] = stripped
                elif columns[0].lower() == 'block':
                    key = None
                elif key is not None:
                    decays[key] += '\n' + stripped

        if decays:
            self.paramCardDict['DECAY'] = decays
        mglog.info('Successfully read in Decay parameters')

    def modify_paramCardDict(self,params={}):
        """ Simple function to update the paramCardDictionary that uses nested dictionaries.
        The input params should also be a set of nested dictionaries
        """

        dict_lower = [v.lower() for v in self.paramCardDict]
        for block in params: #for each block in the params dictionary
            if block.strip().lower() in dict_lower:# if the block is found
                # need to make this case-insensitive
                for value in self.paramCardDict:
                    if block.strip().lower() == value.strip().lower():
                        name = value
                
                for key in params[block]: #look at each key in the block sub-dictionary 
                    k = key.strip()
                    if k in self.paramCardDict[name]: # if the key is in the paramCardDict block then update it
                        self.paramCardDict[name][key] = params[block][key]
                    elif len(k.split(' ',1)) > 1:
                        new_k = k.split(' ',1)[0].strip() + ' ' + k.split(' ',1)[1].strip()
                        if new_k in self.paramCardDict[name]:
                            self.paramCardDict[name][new_k] = params[block][key]
                        else:
                            mglog.warning("Looks like the parameter "+str(block)+" : "+str(key)+" isn't in the parameter card dictionary. Adding now!")
                            self.paramCardDict[name][new_k] = params[block][key]
                    else:
                        # if we can't find it we may be trying to update the parameter based on the name, not the block number
                        found = False
                        for value in self.paramCardDict[name]: 
                            if '# '+str(key)+' ' in str(self.paramCardDict[str(name)][str(value)]): # look at the values for each element in the sub-dictionary 
                                self.paramCardDict[name][value] = params[block][key] # if we find the key in the value, we will update that value
                                found = True
                                break
                        if not found: # if we can't find that value, we will add a new one
                            mglog.warning("Looks like the parameter "+str(block)+" : "+str(key)+" isn't in the parameter card dictionary. Adding now!")
                            self.paramCardDict[name][key] = params[block][key]
                                
            else:# if the block is not in the paramCardDict, we will add the whole block
                self.paramCardDict[block] = params[block]
                
                         
    def write_paramCard(self, output_location=None):
        """Write the updated card, preserving section headers and comments.

        Only BLOCK and DECAY headers delimit sections; empty lines do not.
        Decay dictionary values already contain their header and branching
        ratios, so they must not be written as ordinary key/value entries.
        """
        if self.paramCard_default_loc is None or not os.path.isfile(self.paramCard_default_loc):
            self.paramCard_default_loc = self.paramCard_loc + '.old_to_be_deleted'
            os.rename(self.paramCard_loc, self.paramCard_default_loc)

        with open(self.paramCard_default_loc) as card:
            lines = card.readlines()

        block_names = {name.lower(): name for name in self.paramCardDict}
        written = {name: set() for name in self.paramCardDict}
        output = self.paramCard_loc if output_location is None else output_location
        with open(output, 'w') as newCard:
            def write_entry(name, key):
                value = self.paramCardDict[name][key]
                if name.lower() == 'decay':
                    newCard.write(str(value).rstrip() + '\n')
                else:
                    newCard.write(f'    {key} {value}\n')
                written[name].add(key)

            def finish_block(name):
                if name is not None and name.lower() != 'decay':
                    for key in self.paramCardDict[name]:
                        if key not in written[name]:
                            write_entry(name, key)

            name = None
            for line in lines:
                columns = line.partition('#')[0].split()
                if not columns:
                    newCard.write(line.rstrip('\r\n') + '\n')
                elif columns[0].lower() == 'block':
                    finish_block(name)
                    block = self._block_name(line)
                    if block.lower() not in block_names:
                        raise RuntimeError('Cannot find %s in paramCardDict' % block)
                    name = block_names[block.lower()]
                    newCard.write(line.rstrip() + '\n')
                elif columns[0].lower() == 'decay':
                    finish_block(name)
                    name = block_names['decay']
                    key = columns[1]
                    if key not in written[name]:
                        write_entry(name, key)
                elif name is None:
                    newCard.write(line.rstrip('\r\n') + '\n')
                elif name.lower() != 'decay':
                    key = ' '.join(columns[:-1])
                    write_entry(name, key)
                # Original branching-ratio rows have already been replaced
                # by the complete DECAY entry above.
            finish_block(name)

            # Add newly requested blocks and decays only once, after processing
            # all existing sections (decays need not be contiguous in SLHA).
            for name, settings in self.paramCardDict.items():
                missing = [key for key in settings if key not in written[name]]
                if not missing:
                    continue
                newCard.write('\n')
                if name.lower() != 'decay':
                    newCard.write(f'Block {name}\n')
                for key in missing:
                    write_entry(name, key)

        mglog.info('Finished writing paramCardDict to ' + str(output))
