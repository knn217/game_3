if (~configLoaded.isNil) {

    ~configLoaded = true;

    ~root = thisProcess.nowExecutingPath.dirname;

    ~absPathCommon    = (~root).absolutePath;
    ~absPathSynthdefs = (~root +/+ "../synthdefs").absolutePath;
    ~absPathPatterns  = (~root +/+ "../patterns").absolutePath;

    "Config loaded".postln;
    ~absPathCommon.postln;
    ~absPathSynthdefs.postln;
    ~absPathPatterns.postln;
};