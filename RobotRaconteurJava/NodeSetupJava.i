%javamethodmodifiers RobotRaconteur::CommandLineConfigParser::ParseCommandLine "private";
%rename(_ParseCommandLine) RobotRaconteur::CommandLineConfigParser::ParseCommandLine;

%typemap(javacode) RobotRaconteur::CommandLineConfigParser
%{
    /**
     * Parses the command line arguments containing the options.
     *
     * <p>The results are stored in this instance.</p>
     *
     * @param args the command line arguments
     */
    public void parseCommandLine(String[] args)
    {
        vectorstring args2 = new vectorstring(args);
        _ParseCommandLine(args2);
    }
%}

%include "NodeSetup.i"
