# Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration

# Import(s):
import ROOT
import unittest
import copy
import json

# Gaudi component types of the EventLoop ones ('' is a standalone private tool)
_gaudiComponentTypes = { 'AnaAlgorithm': 'Algorithm',
                         'AnaReentrantAlgorithm': 'Algorithm',
                         'AsgTool': 'AlgTool',
                         'AsgService': 'Service',
                         '': 'AlgTool' }

class CallableStr( str ):
    """A string that returns itself when called

    Lets the name be read both as a Gaudi configurable attribute (`c.name`)
    and with the C++ method that AnalysisBase code calls (`c.name()`).
    """
    def __call__( self ):
        return str( self )

class PythonConfig( ROOT.EL.PythonConfigBase ):
    """Standalone Analysis Component Configuration

    This class is used to describe the configuration of an analysis component
    (a C++ class inheriting from asg::AsgComponentConfig) in Python. It behaves
    similar to an Athena configurable, but is implemented in a much simpler
    way.

    An example of using it in configuring an EventLoop job could look like:

       job = ROOT.EL.Job()
       ...
       from AnaAlgorithm.PythonConfig import PythonConfig
       alg = PythonConfig( "EL::UnitTestAlg2/TestAlg",
                            property = 1.23 )
       alg.setComponentType( "AnaAlgorithm" )
       alg.string_property = "Foo"
       job.algsAdd( alg )

    Note that the python code doesn't know what properties can actually be set
    on any given C++ algorithm. Any mistake made in the Python configuration
    (apart from syntax errors) is only discovered while initialising the
    analysis job.
    """

    # Class/static variable(s):
    printHeaderWidth = 80
    printHeaderPre   = 3

    def __init__( self, typeAndName, **kwargs ):
        """Constructor for an algorithm configuration object

        Keyword arguments:
          typeAndName -- The type/instance name of the algorithm

        Note that you can pass (initial) properties to the constructor like:

           alg = PythonConfig( "EL::UnitTestAlg2/TestAlg",
                               property = 1.23 )
        """

        # Call the base class's constructor. Use the default constructor instead
        # of the one receiving the type and name, to avoid ROOT-10872.
        super().__init__()

        # Gaudi names can contain '::' (it names components in a namespace
        # after their type by default) but EventLoop names can't, so C++ gets
        # '__' instead while python keeps the Gaudi name
        typeName, _, name = typeAndName.partition( '/' )
        self._name = name or typeName
        self.setTypeAndName( f"{typeName}/{self._name.replace( '::', '__' )}" )

        # Initialise the properties of the algorihm:
        self._props = {}

        # (parent config, tool name) once attached as a private tool:
        self._parent = None

        # Set the properties on the object:
        for key, value in kwargs.items():
            setattr( self, key, value )

    def getName( self ):
        """Get the instance name of the algorithm

        This is for compatibility with the getName() function of Athena
        configurables.
        """

        return self.name()

    def getType( self ):
        """Get the type name of the algorithm

        This is for compatibility with the getType() function of Athena
        configurables.
        """

        return self.type()

    # The rest of the Gaudi configurable interface used by ComponentAccumulator

    @property
    def name( self ):
        """The instance name, as a string that can also be called

        This is the Gaudi name, in C++ any '::' is replaced by '__'.
        """
        return CallableStr( self._name )

    @property
    def __cpp_type__( self ):
        """The C++ type name"""
        return self.type()

    @property
    def __component_type__( self ):
        """The Gaudi component type (Algorithm, AlgTool or Service)"""
        return _gaudiComponentTypes.get( self.componentType(),
                                         self.componentType() )

    @property
    def _properties( self ):
        """The properties set so far"""
        return self._props

    def getFullJobOptName( self ):
        """The "type/name" string, also when they are the same"""
        return f'{self.type()}/{self.name}'

    def merge( self, other ):
        """Merge the properties of other into this configuration

        This follows Gaudi configurables: properties only set in other get
        set here (private tools as copies), properties set in both have to
        be equal, and private tools of the same type get merged.
        """
        if self is other:
            return self
        if ( not isinstance( other, PythonConfig ) or
             self.type() != other.type() ):
            raise TypeError( f"cannot merge {_describe( other )} into "
                             f"{self.getFullJobOptName()}" )
        if self.name != other.name:
            raise ValueError( "cannot merge configurations with different "
                              f"names ({self.name} and {other.name})" )
        mergeProperties( self, other, self.name )
        return self

    def __deepcopy__( self, memo ):
        """A copy of this configuration and its private tools, as needed by
        AccumulatorCache (python can't copy the C++ part generically)"""
        return _copyConfig( self, self.name, memo )

    def addSelfToJob( self, job ):
        """add a copy of this config to the EventLoop job object

        Keyword arguments:
          job      -- The job object to add ourself to
        """
        job.algsAdd( self )

    def __getattr__( self, name ):
        """Get a previously set property value from the configuration

        This function allows us to retrieve the value of a property that was
        already set for the algorithm, to possibly use it in some configuration
        decisions in the Python code itself.

        Keyword arguments:
          name -- The name of the property
        """

        # Short-circuit internal/dunder attribute lookups, which are never
        # properties (and would otherwise recurse if '_props' is missing):
        if name.startswith( '_' ):
            raise AttributeError( name )

        # Fail if the property was not (yet) set:
        if name not in self._props:
            raise AttributeError( f"Property '{name}' was not set on "
                                  f"'{self.type()}/{self.name()}'" )

        # Return the property value:
        return self._props[ name ]

    def __setattr__( self, key, value ):
        """Set an algorithm property on an existing configuration object

        This function allows us to set/override properties on an algorithm
        configuration object. Allowing for the following syntax:

           alg = ...
           alg.IntProperty = 66
           alg.FloatProperty = 3.141592
           alg.StringProperty = "Foo"

        Keyword arguments:
          key   -- The key/name of the property
          value -- The value to set for the property
        """

        # Private variables should be set directly:
        if key[ 0 ] == '_':
            return super().__setattr__( key, value )

        # Configs assigned to a property become private tools or service
        # references:
        if setComponentProperty( self, key, self._props, key, value ):
            return

        # Set the property, and remember its value:
        self.setPropertyFromString( key, stringPropValue( value ) )
        self._props[ key ] = copy.deepcopy( value )

    def setPropertyFromString( self, name, value ):
        """Set a property from its string value

        Once this config is attached as a private tool, the parent holds the
        C++ copy of it, so the property is set there.
        """
        if self._parent:
            parent, prefix = self._parent
            return parent.setPropertyFromString( f'{prefix}.{name}', value )
        return super().setPropertyFromString( name, value )

    def _addPrivateToolConfig( self, name, config, inArray ):
        """Copy a config into this one as a private tool, return the tool name

        Like setPropertyFromString, forwarded to the parent once this config
        is attached as a private tool itself.
        """
        if self._parent:
            parent, prefix = self._parent
            fullName = parent._addPrivateToolConfig( f'{prefix}.{name}',
                                                     config, inArray )
            return fullName[ len( prefix ) + 1 : ]
        if inArray:
            return super().addPrivateToolInArray( name, config )
        super().addPrivateTool( name, config ).ignore()
        return name

    def __eq__( self, other ):
        """Check for equality with another object

        The implementation of this is very simple. We only check that the type
        and the name of the algorithms would match.
        """

        # First check that the other object is also an PythonConfig one:
        if not isinstance( other, PythonConfig ):
            return False

        # Now check whether the type and the name of the algorithms agree:
        return ( ( self.type() == other.type() ) and
                 ( self.name() == other.name() ) )

    def __ne__( self, other ):
        # needed, as the C++ base class would compare the objects' addresses
        return not self.__eq__( other )

    def __hash__( self ):
        """Hash consistent with __eq__, so that configurations can be put
        in sets (like ComponentAccumulator does with sequence members)"""
        return hash( ( self.type(), self._name ) )

    def __str__( self ):
        """Print the algorithm configuration in a user friendly way

        This is just to help with debugging configurations, allowing
        the user to get a nice printout of their job configuration.
        """

        name = f'PythonConfig {self.componentType()}/{self.type()}/{self.name()}'
        result = PythonConfig._printHeader( name )
        result += '\n'
        for key, value in sorted( self._props.items() ):
            if isinstance( value, str ):
                printedValue = f"'{value}'"
            else:
                printedValue = value
            result += f"|- {key}: {indentBy( printedValue, '| ' )}\n"
        result += PythonConfig._printFooter( name )
        return result

    def addPrivateTool( self, name, type ):
        """Create a private tool for the algorithm

        This function is used in 'standalone' mode to declare a private tool
        for the algorithm, or a private tool for an already declared private
        tool.

        Can be used like:
          config.addPrivateTool( 'tool1', 'ToolType1' )
          config.addPrivateTool( 'tool1.tool2', 'ToolType2' )

        Keyword arguments:
          name -- The full name of the private tool
          type -- The C++ type of the private tool
        """

        # And now set up the Python object that will take care of setting
        # properties on this tool.

        # Tokenize the tool's name. In case it is a subtool of a tool, or
        # something possibly even deeper.
        toolNames = name.split( '.' )

        # Look up the component that we need to set up the private tool on.
        component = self
        for tname in toolNames[ 0 : -1 ]:
            component = getattr( component, tname )

        # Check that the component doesn't have such a (tool) property yet.
        if hasattr( component, toolNames[ -1 ] ):
            raise RuntimeError( f"Tool with name '{name}' already exists" )

        # Now set up a smart object as a property on that component.
        component._props[ toolNames[ -1 ] ] = PrivateToolConfig( self, name,
                                                                 type )

        # Finally, tell the C++ code what to do.
        self._addPrivateToolConfig(
            name, ROOT.asg.AsgComponentConfig( f'{type}/{name}' ), False )

    def addPrivateToolInArray( self, name, type ):
        """Create a private tool in an array for the algorithm

        This function is used in 'standalone' mode to declare a
        private tool in a tool array for the algorithm, or a private
        tool in a tool array for an already declared private tool.

        Can be used like:
          tool = config.addPrivateToolInArray( 'tool1', 'ToolType1' )
          tool = config.addPrivateToolInArray( 'tool1.tool2', 'ToolType2' )

        Keyword arguments:
          name -- The full name of the private tool
          type -- The C++ type of the private tool
        """

        # And now set up the Python object that will take care of setting
        # properties on this tool.

        # Tokenize the tool's name. In case it is a subtool of a tool, or
        # something possibly even deeper.
        toolNames = name.split( '.' )

        # Look up the component that we need to set up the private tool on.
        component = self
        for tname in toolNames[ 0 : -1 ]:
            component = getattr( component, tname )

        # Finally, tell the C++ code what to do.
        actualName = self._addPrivateToolConfig(
            name, ROOT.asg.AsgComponentConfig( f'{type}/{name}' ), True )

        # Tokenize the actual tool's name. In case it is a subtool of
        # a tool, or something possibly even deeper.
        actualToolNames = actualName.split( '.' )

        # Now set up a smart object as a property on that component.
        config = PrivateToolConfig( self, actualName, type )
        component._props[ actualToolNames[ -1 ] ] = config
        return config

    @staticmethod
    def _printHeader( title ):
        """Produce a nice header when printing the configuration

        This function is used for printing the header of both algorithms
        and tools.

        Keyword arguments:
          indentString -- String used as indentation
          title        -- The title of the algorithm/tool
        """

        preLength = PythonConfig.printHeaderPre
        postLength = PythonConfig.printHeaderWidth - 3 - preLength - \
            len( title )
        return f"/{preLength * '*'} {title} {postLength * '*'}"

    @staticmethod
    def _printFooter( title ):
        """Produce a nice footer when printing the configuration

        This function is used for printing the footer of both algorithms
        and tools.

        Keyword arguments:
          indentString -- String used as indentation
          title        -- The title of the algorithm/tool
        """

        preLength = PythonConfig.printHeaderPre
        postLength = PythonConfig.printHeaderWidth - 12 - preLength - \
            len( title )
        return f"\\{preLength * '-'} (End of {title}) {postLength * '-'}"


class PrivateToolConfig:
    """Standalone Private Tool Configuration

    This class is used to mimic the behaviour of Athena tool configurable
    classes. To be able to set the properties of private tools used by
    dual-use algorithms in a way that's valid for both Athena and EventLoop.
    """

    def __init__( self, algorithm, prefix, type ):
        """Constructor for an private tool configuration object
        """

        self._algorithm = algorithm
        self._prefix = prefix
        self._type = type
        self._props = {}

    def __getattr__( self, name ):
        """Get a previously set property value from the configuration

        This function allows us to retrieve the value of a tool property that
        was already set for an algorithm's private tool, to possibly use it in
        some configuration decisions in the Python code itself.

        Keyword arguments:
          name -- The name of the property
        """

        # Short-circuit internal/dunder attribute lookups, which are never
        # properties (and would otherwise recurse if '_props' is missing):
        if name.startswith( '_' ):
            raise AttributeError( name )

        # Fail if the property was not (yet) set:
        if name not in self._props:
            raise AttributeError(
                f'Property "{name}" was not set on '
                f'"{self._algorithm.type()}/{self._algorithm.name()}.{self._prefix}"' )

        # Return the property value:
        return self._props[ name ]

    def __setattr__( self, key, value ):
        """Set a tool property on an existing configuration object

        This function allows us to set/override properties on a private tool
        of an algorithm configuration object. Allowing for the following syntax:

           alg = ...
           alg.Tool.IntProperty = 66
           alg.Tool.FloatProperty = 3.141592
           alg.Tool.StringProperty = "Foo"

        Keyword arguments:
          key   -- The key/name of the property
          value -- The value to set for the property
        """

        # Private variables should be set directly:
        if key[ 0 ] == '_':
            return super().__setattr__( key, value )

        # Construct the full name, used in the C++ code:
        fullName = self._prefix + "." + key

        # Configs assigned to a property become private tools or service
        # references:
        if setComponentProperty( self._algorithm, fullName, self._props, key,
                                 value ):
            return

        # Set the property, and remember its value:
        self._algorithm.setPropertyFromString( fullName,
                                               stringPropValue( value ) )
        self._props[ key ] = copy.deepcopy( value )

    def __str__( self ):
        """Print the private tool configuration in a user friendly way

        This is just to help with debugging configurations, allowing
        the user to get a nice printout of their job configuration.
        """

        name = f'Private Tool {self._type}/{self._prefix}'
        result = ' \n'
        result += PythonConfig._printHeader( name )
        result += '\n'
        for key, value in sorted( self._props.items() ):
            if isinstance( value, str ):
                printedValue = f"'{value}'"
            else:
                printedValue = value
            result += f"|- {key}: {indentBy( printedValue, '| ' )}\n"
        result += PythonConfig._printFooter( name )
        return result


# The component types EventLoop can configure (see EL::Job)
_componentTypes = { 'AnaAlgorithm', 'AnaReentrantAlgorithm', 'AsgTool',
                    'AsgService' }


class ComponentType:
    """A component type (or C++ namespace) by its C++ name, which
    AthenaConfiguration.ComponentFactory.CompFactory gives without Gaudi

    Calling it creates the configuration of a component of this type, e.g.
    CompFactory.CP.MuonCalibTool( 'MuonCalibTool', IsRun3Geo = True ).
    Without a configurable database a namespace can not be told from a type
    by its name, so CompFactory.CP is a ComponentType too.
    """

    def __init__( self, cppType ):
        self._cppType = cppType

    def __getattr__( self, name ):
        if name.startswith( '__' ):
            raise AttributeError( name )
        return ComponentType( f'{self._cppType}::{name}' )

    def __call__( self, name = None, **kwargs ):
        """The configuration of a component of this type"""
        componentType = str( ROOT.asg.getComponentType( self._cppType ) )
        if componentType not in _componentTypes:
            raise TypeError( f"'{self._cppType}' is not a component that "
                             "EventLoop can configure in this release" )
        # Named after the type by default, like in Gaudi
        config = PythonConfig( f'{self._cppType}/{name or self._cppType}',
                               **kwargs )
        # Tools are private, until ComponentAccumulator.addPublicTool makes
        # them public (AsgTool, created by the EventLoop job)
        config.setComponentType( '' if componentType == 'AsgTool'
                                 else componentType )
        return config


def _isReference( value ):
    """Whether value is a service or public tool, which are created by the
    EventLoop job and only referred to by other components"""
    return ( isinstance( value, PythonConfig ) and
             value.componentType() in ( 'AsgService', 'AsgTool' ) )


def setComponentProperty( config, name, props, key, value ):
    """Set the property called name of config to PythonConfig object(s)

    Services and public tools (the components the EventLoop job creates
    itself) are only referred to by their (C++) type and name. Anything else
    becomes a private tool: the tool(s) are copied into the C++ object of
    config as the private tool (or tool array, for a list) called name, and
    properties set on the tool objects afterwards are forwarded to config.
    The object(s) are remembered in props[key].

    Returns False if value is not a PythonConfig or a list of them.
    """
    if _isReference( value ):
        config.setPropertyFromString( name, value.typeAndName() )
        props[ key ] = value
        return True

    inArray = ( isinstance( value, list ) and len( value ) > 0 and
                all( isinstance( tool, PythonConfig ) for tool in value ) )
    if not inArray and not isinstance( value, PythonConfig ):
        return False
    # shortcut: no arrays of services or public tools, add them when a
    # ported configuration needs them
    if inArray and any( _isReference( tool ) for tool in value ):
        raise NotImplementedError( f"Can not set {name} to a list of services "
                                   "or public tools" )

    # TODO: a private tool (array) can only be set once, and arrays are
    # kept as tuples so += and append fail loudly; support replacing or
    # extending them when a ported configuration needs it
    if key in props:
        raise RuntimeError( f"Private tool '{name}' is already set" )
    tools = value if inArray else [ value ]
    for tool in tools:
        if tool._parent:
            raise RuntimeError( f"'{tool.type()}/{tool.name()}' is already "
                                "attached as a private tool" )
        tool._parent = ( config,
                         config._addPrivateToolConfig( name, tool, inArray ) )
    props[ key ] = tuple( tools ) if inArray else value
    return True


def _isTool( value ):
    """Whether value is a private tool configuration"""
    return ( isinstance( value, PrivateToolConfig ) or
             ( isinstance( value, PythonConfig ) and
               not _isReference( value ) ) )


def _toolType( tool ):
    return tool._type if isinstance( tool, PrivateToolConfig ) else tool.type()


def _isToolArray( value ):
    return ( isinstance( value, tuple ) and len( value ) > 0 and
             all( _isTool( tool ) for tool in value ) )


def _describe( value ):
    """A short description of a value for error messages"""
    if _isTool( value ):
        return f'private tool of type {_toolType( value )}'
    if _isToolArray( value ):
        return f'private tools {[ _toolType( tool ) for tool in value ]}'
    if isinstance( value, PythonConfig ):
        return value.getFullJobOptName()
    return repr( value )


def mergeProperties( target, source, path ):
    """Merge the properties of source into target (both either PythonConfig
    or PrivateToolConfig objects), see PythonConfig.merge"""
    for key, value in source._props.items():
        if key not in target._props:
            _copyProperty( target, key, value, path )
            continue
        mine = target._props[ key ]
        if ( _isTool( mine ) and _isTool( value ) and
             _toolType( mine ) == _toolType( value ) ):
            mergeProperties( mine, value, f'{path}.{key}' )
        # TODO: unlike Gaudi tool arrays have to hold the same tools, as
        # C++ can only append to them and the order is kept
        elif ( _isToolArray( mine ) and _isToolArray( value ) and
               [ ( _toolType( tool ), tool.name ) for tool in mine ] ==
               [ ( _toolType( tool ), tool.name ) for tool in value ] ):
            for myTool, tool in zip( mine, value ):
                mergeProperties( myTool, tool, f'{path}.{key}' )
        elif _isTool( mine ) or _isToolArray( mine ) or mine != value:
            raise ValueError( f"conflicting settings for property {key} of "
                              f"{path}: {_describe( mine )} and "
                              f"{_describe( value )}" )


def _copyProperty( target, key, value, path, memo = None ):
    """Set the property key of target to value. Private tools get copied as
    they can only belong to one component, the rest only for a deep copy
    (with its memo)"""
    # TODO: tools added with addPrivateToolInArray are stored by their entry
    # name (Tools@0), support copying them when merging needs it
    if '@' in key:
        raise NotImplementedError( f"cannot copy {path}.{key}" )
    if _isToolArray( value ):
        value = [ _copyConfig( tool, f'{path}.{key}', memo ) for tool in value ]
    elif _isTool( value ):
        value = _copyConfig( value, f'{path}.{key}', memo )
    elif memo is not None:
        value = copy.deepcopy( value, memo )
    setattr( target, key, value )


def _copyConfig( config, path, memo = None ):
    """A standalone copy of a (private tool) configuration"""
    if isinstance( config, PrivateToolConfig ):
        result = PythonConfig(
            f"{config._type}/{config._prefix.split( '.' )[ -1 ]}" )
    else:
        result = PythonConfig( config.getFullJobOptName() )
        result.setComponentType( config.componentType() )
    for key, value in config._props.items():
        _copyProperty( result, key, value, path, memo )
    return result


def stringPropValue( value ):
    """Helper function producing a string property value"""

    stringValue = str( value )
    if isinstance( value, bool ):
        stringValue = str( int( value ) )
    return stringValue


def indentBy( propValue, indent ):
    """Helper function used in the configuration printout"""

    stringValue = str( propValue )
    result = ""
    for stringLine in stringValue.split( '\n' ):
        if len( result ):
            result += "\n" + indent
        result += stringLine
    return result


#
# Declare some unit tests for the code
#

## Test case for the algorithm type/name handling
class TestAlgTypeAndName( unittest.TestCase ):

    ## Test that the type and name are set correctly when using a single
    #  argument
    def test_singletypename( self ):
        config1 = PythonConfig( "TypeName" )
        self.assertEqual( config1.type(), "TypeName" )
        self.assertEqual( config1.name(), "TypeName" )
        config2 = PythonConfig( "NS::SomeType" )
        self.assertEqual( config2.type(), "NS::SomeType" )
        self.assertEqual( config2.name(), "NS::SomeType" )

    ## Test that specifying the type and name separately in the same string
    #  works as expected.
    def test_typeandname( self ):
        config1 = PythonConfig( "TypeName/InstanceName" )
        self.assertEqual( config1.type(), "TypeName" )
        self.assertEqual( config1.name(), "InstanceName" )
        config2 = PythonConfig( "NS::SomeType/Instance" )
        self.assertEqual( config2.type(), "NS::SomeType" )
        self.assertEqual( config2.name(), "Instance" )

## Test case for the algorithm property handling
class TestAlgProperties( unittest.TestCase ):

    ## Common setup for the tests
    def setUp( self ):
        self.config = PythonConfig( "Type/Name" )

    ## Test that properties that got set, can be read back
    def test_propaccess( self ):
        self.config.Prop1 = "Value1"
        self.config.Prop2 = [ "Value2" ]
        self.assertEqual( self.config.Prop1, "Value1" )
        self.assertEqual( self.config.Prop2, [ "Value2" ] )
        self.assertNotEqual( self.config.Prop1, "Foo" )
        self.assertNotEqual( self.config.Prop2, "Value2" )

    ## Test that an unset property can't be accessed
    def test_nonexistentprop( self ):
        with self.assertRaises( AttributeError ):
            value = self.config.Prop3

## Test case for using private tools
class TestAlgPrivateTool( unittest.TestCase ):

    ## Set up the main algorithm object to test
    def setUp( self ):
        self.config = PythonConfig( "AlgType/AlgName" )

    ## Test setting up and using one private tool
    def test_privatetool( self ):
        self.config.addPrivateTool( "Tool1", "ToolType1" )
        self.config.Tool1.Prop1 = "Value1"
        self.config.Tool1.Prop2 = [ 1, 2, 3 ]
        self.assertEqual( self.config.Tool1.Prop1, "Value1" )
        self.assertEqual( self.config.Tool1.Prop2, [ 1, 2, 3 ] )

    ## Test setting up and using one private tool
    def test_privatetoolarray( self ):
        tool = self.config.addPrivateToolInArray( "Tool1", "ToolType1" )
        tool.Prop1 = "Value1"
        tool.Prop2 = [ 1, 2, 3 ]
        self.assertEqual( tool.Prop1, "Value1" )
        self.assertEqual( tool.Prop2, [ 1, 2, 3 ] )

    ## Test setting up and using a private tool of a private tool
    def test_privatetoolofprivatetool( self ):
        self.config.addPrivateTool( "Tool1", "ToolType1" )
        self.config.addPrivateTool( "Tool1.Tool2", "ToolType2" )
        self.config.Tool1.Tool2.Prop3 = "Foo"
        self.config.Tool1.Tool2.Prop4 = [ "Bar" ]
        self.assertEqual( self.config.Tool1.Tool2.Prop3, "Foo" )
        self.assertEqual( self.config.Tool1.Tool2.Prop4, [ "Bar" ] )

    ## Test that unset properties on the tools can't be used
    def test_nonexistentprop( self ):
        self.config.addPrivateTool( "Tool1", "ToolType1" )
        with self.assertRaises( AttributeError ):
            value = self.config.Tool1.BadProp
        self.config.addPrivateTool( "Tool1.Tool2", "ToolType2" )
        with self.assertRaises( AttributeError ):
            value = self.config.Tool1.Tool2.BadProp

    ## Test that private tools can't be set up on not-yet-declared tools
    def test_nonexistenttool( self ):
        with self.assertRaises( AttributeError ):
            self.config.addPrivateTool( "BadTool.Tool4", "BadToolType" )

## Flatten the C++ state of a config, as EventLoop sees it, into a dictionary
#  of "Tool": type and "Tool.Prop": value entries
def flatCppConfig( config ):
    plain = ROOT.asg.AsgComponentConfig( config )
    state = json.loads( str( ROOT.TBufferJSON.ConvertToJSON(
        plain, ROOT.TClass.GetClass( 'asg::AsgComponentConfig' ), 3 ) ) )
    def flatten( cfg, prefix, result ):
        for prop in cfg[ 'm_propertyValues' ]:
            result[ prefix + prop[ 'first' ] ] = prop[ 'second' ]
        for tool in cfg[ 'm_privateTools' ]:
            toolCfg = tool[ 'second' ][ 'm_config' ]
            result[ prefix + tool[ 'first' ] ] = toolCfg[ 'm_type' ]
            flatten( toolCfg, prefix + tool[ 'first' ] + '.', result )
        return result
    return flatten( state, '', {} )

## Test case for attaching standalone configs as private tools
class TestStandalonePrivateTool( unittest.TestCase ):

    ## Set up the main algorithm object and a standalone tool to test
    def setUp( self ):
        self.config = PythonConfig( "AlgType/AlgName" )
        self.tool = PythonConfig( "ToolType1/ToolName", Prop1 = "Value1" )
        self.tool.addPrivateTool( "Sub", "SubType" )
        self.tool.Sub.Prop2 = 2

    ## Test that the tool and its own private tool get copied over
    def test_attach( self ):
        self.config.Tool1 = self.tool
        self.assertIs( self.config.Tool1, self.tool )
        self.assertEqual( flatCppConfig( self.config ), {
            "Tool1": "ToolType1", "Tool1.Prop1": "Value1",
            "Tool1.Sub": "SubType", "Tool1.Sub.Prop2": "2" } )

    ## Test that changes made after attaching reach the parent
    def test_laterchanges( self ):
        self.config.Tool1 = self.tool
        self.tool.Prop3 = "Value3"
        self.tool.Sub.Prop4 = 4
        self.config.Tool1.Prop5 = [ "Value5" ]
        self.tool.addPrivateTool( "Sub2", "SubType2" )
        self.tool.Sub2.Prop6 = 6
        self.tool.Arr = [ PythonConfig( "ArrType/A" ) ]
        self.tool.Arr[ 0 ].Prop7 = 7
        self.assertEqual( self.tool.Prop3, "Value3" )
        self.assertEqual( flatCppConfig( self.config ), {
            "Tool1": "ToolType1", "Tool1.Prop1": "Value1",
            "Tool1.Prop3": "Value3", "Tool1.Prop5": "['Value5']",
            "Tool1.Sub": "SubType", "Tool1.Sub.Prop2": "2",
            "Tool1.Sub.Prop4": "4",
            "Tool1.Sub2": "SubType2", "Tool1.Sub2.Prop6": "6",
            "Tool1.Arr@0": "ArrType", "Tool1.Arr@0.Prop7": "7" } )

    ## Test attaching to an already declared private tool, and nesting
    #  standalone tools before attaching the outer one
    def test_nested( self ):
        inner = PythonConfig( "InnerType/Inner" )
        self.tool.Inner = inner
        self.config.addPrivateTool( "Tool1", "ToolType0" )
        self.config.Tool1.Tool2 = self.tool
        inner.Prop3 = 3
        self.assertIs( self.config.Tool1.Tool2.Inner, inner )
        self.assertEqual( flatCppConfig( self.config ), {
            "Tool1": "ToolType0",
            "Tool1.Tool2": "ToolType1", "Tool1.Tool2.Prop1": "Value1",
            "Tool1.Tool2.Sub": "SubType", "Tool1.Tool2.Sub.Prop2": "2",
            "Tool1.Tool2.Inner": "InnerType",
            "Tool1.Tool2.Inner.Prop3": "3" } )

    ## Test passing a tool to the constructor, like CompFactory configurables
    def test_constructor( self ):
        config = PythonConfig( "AlgType/AlgName", Tool1 = self.tool )
        self.assertIs( config.Tool1, self.tool )
        self.assertEqual( flatCppConfig( config )[ "Tool1.Prop1" ], "Value1" )

    ## Test attaching a list of tools as a tool array
    def test_array( self ):
        other = PythonConfig( "ToolType2/Other" )
        self.config.Tools = [ self.tool, other ]
        other.Prop3 = 3
        self.assertEqual( self.config.Tools, ( self.tool, other ) )
        self.assertEqual( flatCppConfig( self.config ), {
            "Tools@0": "ToolType1", "Tools@0.Prop1": "Value1",
            "Tools@0.Sub": "SubType", "Tools@0.Sub.Prop2": "2",
            "Tools@1": "ToolType2", "Tools@1.Prop3": "3" } )

    ## Test the unsupported cases fail loudly
    def test_errors( self ):
        self.config.Tool1 = self.tool
        with self.assertRaises( RuntimeError ):
            PythonConfig( "AlgType/Other" ).Tool1 = self.tool
        with self.assertRaises( RuntimeError ):
            self.config.Tool1 = PythonConfig( "ToolType2/Other" )
        self.config.Tools = [ PythonConfig( "ToolType2/Other" ) ]
        with self.assertRaises( TypeError ):
            self.config.Tools += [ PythonConfig( "ToolType3/Third" ) ]

    ## Test that services are referred to by their C++ type and name, not
    #  copied like private tools
    def test_service( self ):
        service = PythonConfig( "NS::SvcType", Prop3 = 3 )
        service.setComponentType( "AsgService" )
        self.config.Svc = service
        self.config.Tool1 = self.tool
        self.tool.Svc = service
        self.assertIs( self.config.Svc, service )
        self.assertEqual( flatCppConfig( self.config ), {
            "Svc": "NS::SvcType/NS__SvcType",
            "Tool1": "ToolType1", "Tool1.Prop1": "Value1",
            "Tool1.Sub": "SubType", "Tool1.Sub.Prop2": "2",
            "Tool1.Svc": "NS::SvcType/NS__SvcType" } )

    ## Test that public tools are referred to like services, but not in
    #  arrays yet
    def test_publicTool( self ):
        tool = PythonConfig( "NS::ToolType/PublicTool" )
        tool.setComponentType( "AsgTool" )
        self.config.Tool1 = tool
        self.assertIs( self.config.Tool1, tool )
        self.assertEqual( flatCppConfig( self.config ),
                          { "Tool1": "NS::ToolType/PublicTool" } )
        with self.assertRaises( NotImplementedError ):
            self.config.Tools = [ tool ]

## Test case for the Gaudi configurable interface used by ComponentAccumulator
class TestConfigurableInterface( unittest.TestCase ):

    ## Test that the name works as an attribute and as a method
    def test_name( self ):
        config = PythonConfig( "NS::Type/Name" )
        self.assertEqual( config.name, "Name" )
        self.assertEqual( config.name(), "Name" )
        self.assertEqual( config.getName(), "Name" )
        self.assertEqual( f"{config.name}", "Name" )

    ## Test that Gaudi names with '::' stay in python, while C++ gets a
    #  valid EventLoop name
    def test_namespacedname( self ):
        for typeAndName in [ "NS::Type/NS::Name", "NS::Type/NS::Type",
                             "NS::Type" ]:
            config = PythonConfig( typeAndName )
            name = typeAndName.split( "/" )[ -1 ]
            self.assertEqual( config.name, name )
            self.assertEqual( config.getFullJobOptName(), f"NS::Type/{name}" )
            self.assertEqual( config.typeAndName(),
                              f"NS::Type/{name.replace( '::', '__' )}" )

    ## Test the type accessors
    def test_type( self ):
        self.assertEqual( PythonConfig( "NS::Type/Name" ).__cpp_type__,
                          "NS::Type" )
        self.assertEqual( PythonConfig( "NS::Type/Name" ).getFullJobOptName(),
                          "NS::Type/Name" )
        self.assertEqual( PythonConfig( "NS::Type" ).getFullJobOptName(),
                          "NS::Type/NS::Type" )

    ## Test the mapping of the EventLoop component types to Gaudi ones
    def test_componenttype( self ):
        for elType, gaudiType in [ ( "AnaAlgorithm", "Algorithm" ),
                                   ( "AnaReentrantAlgorithm", "Algorithm" ),
                                   ( "AsgTool", "AlgTool" ),
                                   ( "AsgService", "Service" ),
                                   ( "", "AlgTool" ),
                                   ( "Unknown", "Unknown" ) ]:
            config = PythonConfig( "Type/Name" )
            config.setComponentType( elType )
            self.assertEqual( config.__component_type__, gaudiType )

    ## Test that the set properties are visible, private tools included
    def test_properties( self ):
        tool = PythonConfig( "ToolType/ToolName" )
        config = PythonConfig( "Type/Name", Prop1 = "Value1", Tool1 = tool )
        self.assertEqual( config._properties.keys(), { "Prop1", "Tool1" } )
        self.assertEqual( config._properties[ "Prop1" ], "Value1" )
        self.assertIs( config._properties[ "Tool1" ], tool )

## Test case for merging configurations, which ComponentAccumulator uses to
#  deduplicate components
class TestMerge( unittest.TestCase ):

    ## Set up two configurations of the same component
    def setUp( self ):
        self.config = PythonConfig( "AlgType/AlgName", Prop1 = "Value1" )
        self.other = PythonConfig( "AlgType/AlgName", Prop2 = [ 2 ] )

    ## Test that properties set on either side end up in the result
    def test_properties( self ):
        self.other.Prop1 = "Value1"
        self.assertIs( self.config.merge( self.other ), self.config )
        self.assertIs( self.config.merge( self.config ), self.config )
        self.assertEqual( self.config._properties,
                          { "Prop1": "Value1", "Prop2": [ 2 ] } )
        self.assertEqual( flatCppConfig( self.config ),
                          { "Prop1": "Value1", "Prop2": "[2]" } )

    ## Test that different types, names, values or tool types don't merge
    def test_conflicts( self ):
        with self.assertRaises( TypeError ):
            self.config.merge( PythonConfig( "OtherType/AlgName" ) )
        with self.assertRaises( ValueError ):
            self.config.merge( PythonConfig( "AlgType/OtherName" ) )
        with self.assertRaises( ValueError ):
            self.config.merge( PythonConfig( "AlgType/AlgName",
                                             Prop1 = "Value2" ) )
        # services are the same by type and name, not by object
        for config in [ self.config, self.other ]:
            service = PythonConfig( "SvcType/Svc" )
            service.setComponentType( "AsgService" )
            config.Svc = service
        self.assertFalse( self.config.Svc != self.other.Svc )
        self.config.merge( self.other )
        self.config.Tool1 = PythonConfig( "ToolType1/Tool1" )
        self.other.Tool1 = PythonConfig( "ToolType2/Tool1" )
        with self.assertRaises( ValueError ):
            self.config.merge( self.other )

    ## Test that private tools of the same type get merged, also the ones
    #  added with addPrivateTool
    def test_tools( self ):
        self.config.Tool1 = PythonConfig( "ToolType1/Tool1", Prop3 = 3 )
        self.other.Tool1 = PythonConfig( "ToolType1/Tool1", Prop4 = 4 )
        self.config.addPrivateTool( "Tool2", "ToolType2" )
        self.config.Tool2.Prop5 = 5
        self.other.addPrivateTool( "Tool2", "ToolType2" )
        self.other.Tool2.Prop6 = 6
        self.config.merge( self.other )
        self.assertEqual( self.config.Tool1.Prop4, 4 )
        self.assertEqual( flatCppConfig( self.config ), {
            "Prop1": "Value1", "Prop2": "[2]",
            "Tool1": "ToolType1", "Tool1.Prop3": "3", "Tool1.Prop4": "4",
            "Tool2": "ToolType2", "Tool2.Prop5": "5", "Tool2.Prop6": "6" } )
        self.other.Tool1.Prop3 = 33
        with self.assertRaises( ValueError ):
            self.config.merge( self.other )

    ## Test that tools only set on the other side get copied, as a tool can
    #  only belong to one component, while services are only referred to
    def test_copy( self ):
        service = PythonConfig( "SvcType/Svc" )
        service.setComponentType( "AsgService" )
        tool = PythonConfig( "ToolType1/Tool1", Prop3 = 3, Svc = service )
        tool.addPrivateTool( "Sub", "SubType" )
        tool.Sub.Prop4 = 4
        self.other.Tool1 = tool
        self.other.Tools = [ PythonConfig( "ToolType2/Tool2", Prop5 = 5 ) ]
        self.other.addPrivateTool( "Tool3", "ToolType3" )
        self.config.merge( self.other )
        self.assertIsNot( self.config.Tool1, tool )
        self.assertIs( self.config.Tool1.Svc, service )
        self.assertEqual( flatCppConfig( self.config ), {
            "Prop1": "Value1", "Prop2": "[2]",
            "Tool1": "ToolType1", "Tool1.Prop3": "3",
            "Tool1.Svc": "SvcType/Svc",
            "Tool1.Sub": "SubType", "Tool1.Sub.Prop4": "4",
            "Tools@0": "ToolType2", "Tools@0.Prop5": "5",
            "Tool3": "ToolType3" } )
        # the original tool stays with the other configuration
        tool.Prop6 = 6
        self.assertEqual( flatCppConfig( self.other )[ "Tool1.Prop6" ], "6" )
        self.assertNotIn( "Tool1.Prop6", flatCppConfig( self.config ) )

    ## Test that tool arrays have to hold the same tools to get merged
    def test_arrays( self ):
        self.config.Tools = [ PythonConfig( "ToolType1/A", Prop3 = 3 ) ]
        self.other.Tools = [ PythonConfig( "ToolType1/A", Prop4 = 4 ) ]
        self.config.merge( self.other )
        self.assertEqual( flatCppConfig( self.config )[ "Tools@0.Prop4" ], "4" )
        third = PythonConfig( "AlgType/AlgName" )
        third.Tools = [ PythonConfig( "ToolType1/A" ),
                        PythonConfig( "ToolType1/B" ) ]
        with self.assertRaises( ValueError ):
            self.config.merge( third )
        third = PythonConfig( "AlgType/AlgName" )
        third.addPrivateToolInArray( "OtherTools", "ToolType1" )
        with self.assertRaises( NotImplementedError ):
            self.config.merge( third )

## Test case for deep copies, which AccumulatorCache makes of configurations
class TestDeepCopy( unittest.TestCase ):

    ## Test that the copy has the same configuration with its own private
    #  tools, while a service gets copied only once (using the memo)
    def test_deepcopy( self ):
        service = PythonConfig( "SvcType/Svc" )
        service.setComponentType( "AsgService" )
        config = PythonConfig( "NS::AlgType/NS::AlgName", Prop1 = [ 1 ],
                               Svc = service, Tool1 = PythonConfig(
                                   "ToolType1/Tool1", Prop2 = 2 ) )
        config.setComponentType( "AnaAlgorithm" )
        config.addPrivateTool( "Tool2", "ToolType2" )
        config.Tool2.Prop3 = 3
        configCopy, serviceCopy = copy.deepcopy( [ config, service ] )
        self.assertEqual( flatCppConfig( configCopy ), flatCppConfig( config ) )
        self.assertEqual( configCopy.getFullJobOptName(),
                          "NS::AlgType/NS::AlgName" )
        self.assertEqual( configCopy.componentType(), "AnaAlgorithm" )
        self.assertIs( configCopy.Svc, serviceCopy )
        configCopy.Tool1.Prop2 = 22
        self.assertEqual( flatCppConfig( config )[ "Tool1.Prop2" ], "2" )

## Test case for the component types which the CompFactory of
#  AthenaConfiguration.ComponentFactory gives without Gaudi
class TestComponentFactory( unittest.TestCase ):

    ## Get the factory (not at import, as it imports this module)
    def setUp( self ):
        from AthenaConfiguration.ComponentFactory import CompFactory
        self.factory = CompFactory

    ## Test the different ways of naming the type, and the default name
    def test_lookup( self ):
        factory = self.factory
        for config in [ factory.CP.AsgSelectionAlg( 'Alg' ),
                        factory.getComp( 'CP::AsgSelectionAlg' )( 'Alg' ),
                        factory.getComps( 'CP::AsgSelectionAlg' )[ 0 ](
                            name = 'Alg' ) ]:
            self.assertEqual( config.getFullJobOptName(),
                              'CP::AsgSelectionAlg/Alg' )
        config = factory.CP.AsgSelectionAlg()
        self.assertEqual( config.name, 'CP::AsgSelectionAlg' )
        self.assertEqual( config.typeAndName(),
                          'CP::AsgSelectionAlg/CP__AsgSelectionAlg' )

    ## Test that each kind of component gets its EventLoop type, with tools
    #  private until they are added as public ones
    def test_componenttype( self ):
        for cppType, componentType, gaudiType in [
                ( 'CP::AsgSelectionAlg', 'AnaAlgorithm', 'Algorithm' ),
                ( 'CP::AsgLeptonTrackSelectionAlg', 'AnaReentrantAlgorithm',
                  'Algorithm' ),
                ( 'CP::AsgFlagSelectionTool', '', 'AlgTool' ),
                ( 'CP::SystematicsSvc', 'AsgService', 'Service' ) ]:
            config = self.factory.getComp( cppType )( 'Name' )
            self.assertEqual( config.componentType(), componentType )
            self.assertEqual( config.__component_type__, gaudiType )

    ## Test that sequences are EventLoop ones, which the helpers of
    #  AthenaCommon.CFElements (used by ComponentAccumulator) work with
    def test_sequences( self ):
        from AnaAlgorithm.AlgSequence import AlgSequence
        from AthenaCommon.CFElements import (
            seqAND, isSequence, findSubSequence, findAlgorithm, iterSequences,
            checkSequenceConsistency, findAllAlgorithmsByName )
        self.assertIs( self.factory.AthSequencer, AlgSequence )
        alg = self.factory.CP.AsgSelectionAlg( 'Alg' )
        top = self.factory.AthSequencer( 'Top', StopOverride = True )
        sub = seqAND( 'Sub', [ alg ] )
        top.Members.append( sub )
        checkSequenceConsistency( top )
        self.assertEqual( top._properties, { 'StopOverride': True } )
        self.assertTrue( isSequence( sub ) )
        self.assertFalse( isSequence( alg ) )
        self.assertIs( findSubSequence( top, 'Sub' ), sub )
        self.assertIs( findAlgorithm( top, 'Alg' ), alg )
        self.assertEqual( findAllAlgorithmsByName( top ),
                          { 'Alg': [ ( alg, sub, 0 ) ] } )
        self.assertEqual( [ s.getName() for s in iterSequences( top ) ],
                          [ 'Top', 'Sub', 'Alg' ] )

    ## Test that the component type comes from the component factory maps,
    #  without loading the library of the component
    def test_noload( self ):
        self.factory.CP.AsgSelectionAlg( 'Alg' )
        self.assertFalse( '/libAsgAnalysisAlgorithms.so' in
                          str( ROOT.gSystem.GetLibraries() ),
                          'the component library got loaded' )

    ## Test that properties, private tools included, get set
    def test_properties( self ):
        tool = self.factory.CP.AsgFlagSelectionTool(
            'Tool', selectionFlags = [ 'flag' ] )
        alg = self.factory.CP.AsgSelectionAlg(
            'Alg', particles = 'Jets', selectionTool = tool )
        self.assertEqual( alg.particles, 'Jets' )
        self.assertIs( alg.selectionTool, tool )

    ## Test that the dual-use code still knows it is not running in Athena
    def test_dualuse( self ):
        import AnaAlgorithm.DualUseConfig as DualUseConfig
        from AnaAlgorithm.AlgSequence import AlgSequence
        from AthenaConfiguration.ComponentFactory import (
            isComponentAccumulatorCfg )
        self.assertTrue( isComponentAccumulatorCfg() )
        self.assertFalse( DualUseConfig.isAthena )
        self.assertEqual( AlgSequence.__module__, 'AnaAlgorithm.AlgSequence' )

    ## Test that types EventLoop can't configure fail right away
    def test_unknown( self ):
        for componentType in [ self.factory.StoreGateSvc,
                               self.factory.EL.Detail.EventCountModule,
                               self.factory.CP.IAsgSelectionTool ]:
            with self.assertRaises( TypeError ):
                componentType( 'Name' )
