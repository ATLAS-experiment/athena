# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

from AthenaConfiguration.AthConfigFlags import isGaudiEnv

# Check if we are in Athena (by Gaudi, as AnalysisBase has an EventLoop
# version of CompFactory). If yes, just use that code.
if isGaudiEnv():
    from AthenaConfiguration.ComponentFactory import CompFactory, isComponentAccumulatorCfg
    if isComponentAccumulatorCfg():
        AlgSequence = CompFactory.AthSequencer
    else:
        from AthenaCommon.AlgSequence import AthSequencer as AlgSequence
else:

    # If not, then we implement a standalone version of it...

    # Import(s):
    import unittest
    from AnaAlgorithm.AnaAlgorithmConfig import AnaAlgorithmConfig, indentBy
    from AnaAlgorithm.PythonConfig import CallableStr, PythonConfig

    class AlgSequence:
        """Standalone algorithm sequence

        This is a light-weight emulation of Athena's AthSequencer class,
        implementing a simple algorithm sequence for EventLoop jobs.
        """

        def __init__( self, name = "AlgSequence", **properties ):
            """Algorithm sequence constructor

            Keyword arguments:
              name       -- The name of the algorithm sequence (for debugging)
              properties -- AthSequencer properties, like ModeOR. Except for
                            Members they are only kept for ComponentAccumulator
                            (to check them when merging sequences), as
                            EventLoop runs all algorithms of all sequences.
            """

            # Set up the member variables:
            self._name = name
            self._algsAndSequences = list( properties.pop( 'Members', [] ) )
            self._properties = properties

            return

        @property
        def name( self ):
            """The name of this sequence, as a string that can also be called

            Mainly for debugging purposes, and for when we are embedding
            one sequence into another one.
            """

            return CallableStr( self._name )

        # The rest of the Athena sequencer interface used by
        # ComponentAccumulator
        __cpp_type__ = 'AthSequencer'
        __component_type__ = 'Algorithm'

        def getName( self ):
            """The name of this sequence, like for Athena configurables"""

            return self._name

        def getFullJobOptName( self ):
            """The "type/name" string, like for Athena configurables"""

            return f'{self.__cpp_type__}/{self._name}'

        @property
        def Members( self ):
            """The algorithms and sequences in this sequence, like for the
            Athena sequencer (the list itself, so it can be modified)"""

            return self._algsAndSequences

        @Members.setter
        def Members( self, members ):
            self._algsAndSequences = list( members )

        def insert( self, index, algOrSeq ):
            """Insert one algorithm/sequence into this sequence

            This allows us to extend existing sequences with a greater
            flexibility.

            Keyword arguments:
              index    -- The index to insert the algorithm/sequence under
              algOrSeq -- The object to insert
            """

            return self.__iadd__( algOrSeq, index = index )

        def addSelfToJob( self, job ):
            """add a copy of this config to the EventLoop job object

            Keyword arguments:
              job      -- The job object to add ourself to
            """
            for alg in self:
                alg.addSelfToJob (job)

        def __getitem__( self, index ):
            """Return one algorithm/sequence from the sequence by index

            This is to allow getting the n'th element of an algorithm sequence
            (which itself may either be an algorithm or a sequence),
            including the n'th element from the back of it if needed.

            Keyword arguments:
              index -- The index of the algorithm/sequence to get from the
                       sequence
            """

            return self._algsAndSequences[ index ]

        def __getattr__( self, name ):
            """Access one algorithm/sequence in this sequence, by name

            This is to allow modifying the properties of algorithms in a
            sequence that was set up centrally.

            Keyword arguments:
              name -- The name of the algorithm/sequence to look up in the
                      sequence
            """

            # Short-circuit internal/dunder attribute lookups, which must never
            # be answered from the sequence contents (and would otherwise
            # recurse if '_algsAndSequences' itself is missing):
            if name.startswith( '_' ):
                raise AttributeError( name )

            # Look up the algorithm by name:
            for algOrSeq in self._algsAndSequences:
                if algOrSeq.name() == name:
                    return algOrSeq

            # If no algorithm with this name was found, that's a problem:
            raise AttributeError( f'Algorithm/sequence with name "{name}" was '
                                  'not found' )

        def __delattr__( self, name ):
            """Remove one algorithm/sequence from this sequence, by name

            This is to allow removing algorithms (or even sequences) from this
            sequence in case that would be needed.

            Keyword arguments:
              name -- The name of the algorithm/sequence to delete from the
                      sequence
            """

            # Look up the algorithm by name:
            for algOrSeq in self._algsAndSequences:
                if algOrSeq.name() == name:
                    # If we found it, remove it:
                    self._algsAndSequences.remove( algOrSeq )
                    return

            # If no algorithm/sequence with this name was found, that's a
            # problem:
            raise AttributeError( f'Algorithm/sequence with name "{name}" was '
                                  'not found' )

        def __iter__( self ):
            """Create an iterator over all the algorithms of this sequence

            This is to allow for a Python-like iteration over all algorithms
            that are part of the sequence. This includes iterating over the
            algorithms that may be in sub-sequences of this sequence.
            """

            # Create the iterator to process the internal list of algorithms:
            return AlgSequenceIterator( self._algsAndSequences )

        def __iadd__( self, algOrSeq, index = None ):
            """Add one algorithm/sequence to the sequence

            This function is used to add one algorithm (or algorithm sequence)
            to the sequence object, using the '+=' operator.

            Keyword arguments:
              algOrSeq -- The algorithm/sequence to add to the sequence
            """

            # Check that the received object is of the right type:
            if not isinstance( algOrSeq, ( AnaAlgorithmConfig, PythonConfig,
                                           AlgSequence ) ):
                raise TypeError( 'The received object is not of type '
                                 'AnaAlgorithmConfig or PythonConfig or AlgSequence' )

            # Now check if an equivalent algorithm/sequence is already in the
            # list. As that's also an error.
            if algOrSeq in self:
                raise RuntimeError( f'Algorithm/sequence {algOrSeq.name()} is '
                                    'already in this sequence' )

            # Add the algorithm/sequence to the internal list:
            if index is None:
                self._algsAndSequences.append( algOrSeq )
            else:
                self._algsAndSequences.insert( index, algOrSeq )

            # Return the modified object:
            return self

        def __eq__( self, other ):
            """Check for equality with another object

            The implementation of this is very simple. We only check that
            the name of the sequences would match.

            Keyword arguments:
              other -- The object to compare this one against
            """

            # First check that the other object is also an AlgSequence one:
            if not isinstance( other, AlgSequence ):
                return False

            # Base the equality purely on the name of the sequence. This may
            # need to be made smarter at one point.
            return ( self.name() == other.name() )

        def __hash__( self ):
            """Hash consistent with __eq__, so that sequences can be put in
            sets (like AthenaCommon.CFElements does)"""

            return hash( self._name )

        def __bool__( self ):
            """A sequence is true also when empty, like the Athena sequencer
            (ComponentAccumulator relies on that, despite __len__)"""

            return True

        def __str__( self ):
            """Print the algorithm sequence in a user-friendly way

            This function takes care of printing the full configuration of every
            algorithm in the sequence.
            """

            result = AnaAlgorithmConfig._printHeader( f'AlgSequence/{self.name()}' )
            result += '\n'
            for algOrSeq in self._algsAndSequences:
                result += f"| {indentBy( str( algOrSeq ), '| ' )}\n"
            result += AnaAlgorithmConfig._printFooter( f'AlgSequence/{self.name()}' )
            return result

        def __len__( self ):
            """Return the size/length of the algorithm sequence

            Just returning the number of algorithms and sequences that are in
            this sequence. So this is not a recursive count.
            """

            return len( self._algsAndSequences )

    class AlgSequenceIterator:
        """Iterator over a standalone algorithm sequence

        This custom class is needed to implement a "recursive iteration", which
        would loop over all algorithms in a sequence that itself may have
        sub-sequences inside of it.
        """

        def __init__( self, sequence ):
            """Constructor for the algorithm sequence iterator

            Keyword arguments:
              sequence -- The sequence to iterate over (recursively)
            """

            # Set up the internal variables:
            self._sequence = sequence
            self._index = 0
            self._iterator = None

            return

        def __iter__( self ):
            """Function making this iterator iterable itself
            """
            return self

        def __next__( self ):
            """Function implementing the recursive iteration over an AlgSequence

            This is where most of the logic is. The iterator loops over the
            elements of the AlgSequence that was given to it, one by one. When
            it finds an element in the AlgSequence that itself is also an
            AlgSequence, then it creates a helper iterator object that would
            process that sub-sequence, and continue the iteration using that
            helper.

            The end result is that the iteration should loop over every
            algorithm in the sequence and its sub-sequences.
            """

            # First off, check whether we reached the end of the sequence.
            if self._index >= len( self._sequence ):
                raise StopIteration()

            # If not, check whether we are currently iterating over a
            # sub-sequence.
            if self._iterator:
                try:
                    return self._iterator.__next__()
                except StopIteration:
                    # If the sub-sequence is exhaused, then switch to the
                    # next element in our sequence, and call this function
                    # recursively.
                    self._index += 1
                    self._iterator = None
                    return self.__next__()

            # If we are not iterating over a sub-sequence at the moment, let's
            # just take the next element of our sequence.
            element = self._sequence[ self._index ]

            # If this element is a sequence itself, then switch to "sub-sequence
            # iterating mode", and call this function recursively in that mode.
            if isinstance( element, AlgSequence ):
                self._iterator = AlgSequenceIterator( element )
                return self.__next__()

            # Apparently it's an algorithm we found. So update the internal
            # index, and simply return the algorithm.
            self._index += 1
            return element

    #
    # Unit tests for the code
    #

    ## Test case for the Athena sequencer interface used by
    #  ComponentAccumulator
    class TestAlgSequenceAthenaInterface( unittest.TestCase ):

        ## Test the name, the properties and the Members list
        def test_interface( self ):
            alg1 = PythonConfig( 'AlgType1/Algorithm1' )
            seq = AlgSequence( 'TestSequence', StopOverride = True,
                               Members = [ alg1 ] )
            self.assertEqual( seq.name, 'TestSequence' )
            self.assertEqual( seq.name(), 'TestSequence' )
            self.assertEqual( seq.getName(), 'TestSequence' )
            self.assertEqual( seq._properties, { 'StopOverride': True } )
            seq.Members.append( PythonConfig( 'AlgType2/Algorithm2' ) )
            self.assertEqual( [ alg.name for alg in seq ],
                              [ 'Algorithm1', 'Algorithm2' ] )
            seq.Members = [ alg1 ]
            self.assertEqual( len( seq ), 1 )
            self.assertTrue( AlgSequence( 'EmptySequence' ) )
            return

    ## Test case for a sequence with only algorithms in it
    class TestAlgSequenceWithAlgs( unittest.TestCase ):

        ## Function setting up the sequence to be tested
        def setUp( self ):
            self.seq = AlgSequence( 'TestSequence' )
            self.seq += AnaAlgorithmConfig( 'AlgType1/Algorithm1' )
            self.seq += AnaAlgorithmConfig( 'AlgType2/Algorithm2' )
            return

        ## Test basic features of the algorithm sequence
        def test_sequenceBasics( self ):
            self.assertEqual( self.seq.name(), 'TestSequence' )
            self.assertEqual( len( self.seq ), 2 )
            return

        ## Test index lookup operations on the algorithm sequence
        def test_indexLookup( self ):
            self.assertEqual( self.seq[ 0 ].name(), 'Algorithm1' )
            self.assertEqual( self.seq[ 1 ].name(), 'Algorithm2' )
            with self.assertRaises( IndexError ):
                self.seq[ 2 ]
            return

        ## Test 'by name' lookup operations on the algorithm sequence
        def test_nameLookup( self ):
            self.assertEqual( self.seq.Algorithm1.type(), 'AlgType1' )
            self.assertEqual( self.seq.Algorithm2.type(), 'AlgType2' )
            with self.assertRaises( AttributeError ):
                self.seq.Algorithm3.type()
            return

        ## Test the ability to iterate over the algorithms in the sequence
        def test_iteration( self ):
            algNames = [ alg.name() for alg in self.seq ]
            self.assertEqual( algNames, [ 'Algorithm1', 'Algorithm2' ] )
            return

        ## Test the insertion of one algorithm
        def test_insertAlg( self ):
            self.seq.insert( 1, AnaAlgorithmConfig( 'AlgType3/Algorithm3' ) )
            self.assertEqual( len( self.seq ), 3 )
            self.assertEqual( self.seq[ 0 ].name(), 'Algorithm1' )
            self.assertEqual( self.seq[ 1 ].name(), 'Algorithm3' )
            self.assertEqual( self.seq[ 2 ].name(), 'Algorithm2' )
            return

        ## Test the insertion of one algorithm at the front of the sequence
        def test_insertAlgAtFront( self ):
            self.seq.insert( 0, AnaAlgorithmConfig( 'AlgType3/Algorithm3' ) )
            self.assertEqual( len( self.seq ), 3 )
            self.assertEqual( self.seq[ 0 ].name(), 'Algorithm3' )
            self.assertEqual( self.seq[ 1 ].name(), 'Algorithm1' )
            self.assertEqual( self.seq[ 2 ].name(), 'Algorithm2' )
            return

        ## Test the deletion of an algorithm
        def test_deleteAlg( self ):
            del self.seq.Algorithm1
            self.assertEqual( len( self.seq ), 1 )
            self.assertEqual( self.seq[ 0 ].name(), 'Algorithm2' )
            return

    ## Test case for a sequence with algorithms and sub-sequences
    class TestAlgSequenceWithAlgsAndSeqs( unittest.TestCase ):

        ## Function setting up the (elaborate) sequence to be tested
        def setUp( self ):
            self.seq = AlgSequence( 'MainSequence' )
            self.seq += AnaAlgorithmConfig( 'PreSelectionAlg/PreSelection' )
            self.seq += AlgSequence( 'MuonSequence' )
            self.seq.MuonSequence += \
              AnaAlgorithmConfig( 'MuonAnalysisAlg/MuonAnalysis' )
            self.seq.MuonSequence += \
              AnaAlgorithmConfig( 'MuonHistoAlg/MuonHistogramming' )
            self.seq += AlgSequence( 'JetSequence' )
            self.seq.JetSequence += AlgSequence( 'JetPreSequence' )
            self.seq.JetSequence.JetPreSequence += \
              AnaAlgorithmConfig( 'JetPreSelectorAlg/JetPreSelector' )
            self.seq.JetSequence.JetPreSequence += \
              AnaAlgorithmConfig( 'JetDecoratorAlg/JetDecorator' )
            self.seq.JetSequence += \
              AnaAlgorithmConfig( 'JetAnalysisAlg/JetAnalysis' )
            self.seq.JetSequence += \
              AnaAlgorithmConfig( 'JetHistoAlg/JetHistogramming' )
            self.seq += AnaAlgorithmConfig( 'PostProcessingAlg/PostProcessing' )
            return

        ## Test basic features of the algorithm sequence
        def test_sequenceBasics( self ):
            self.assertEqual( len( self.seq ), 4 )
            return

        ## Test index lookup operations on the algorithm sequence
        def test_indexLookup( self ):
            self.assertEqual( self.seq[ 0 ].name(), 'PreSelection' )
            self.assertEqual( self.seq[ 2 ].name(), 'JetSequence' )
            with self.assertRaises( IndexError ):
                self.seq[ 4 ]
            return

        ## Test 'by name' lookup operations on the algorithm sequence
        def test_nameLookup( self ):
            self.assertEqual( self.seq.MuonSequence.MuonAnalysis.type(),
                              'MuonAnalysisAlg' )
            self.assertEqual( self.seq.JetSequence.JetHistogramming.type(),
                              'JetHistoAlg' )
            self.assertEqual( self.seq.JetSequence.JetPreSequence.JetDecorator.type(),
                              'JetDecoratorAlg' )
            with self.assertRaises( AttributeError ):
                self.seq.MuonSequence.InvalidAlg.type()
            return

        ## Test the ability to iterate over the algorithms in the sequence
        def test_iteration( self ):
            algNames = [ alg.name() for alg in self.seq ]
            self.assertEqual( algNames, [ 'PreSelection', 'MuonAnalysis',
                                          'MuonHistogramming', 'JetPreSelector',
                                          'JetDecorator', 'JetAnalysis',
                                          'JetHistogramming',
                                          'PostProcessing' ] )
            return
