var out_path = "OUTPATH".getenv; // Grabs the path from the terminal
var score, pattern;

// Load defines
("./common/define.scd").loadRelative;
// Load sythdefs
(~absPathSynthdefs +/+ "piano.scd").load;
// Load pattern
pattern = (~absPathPatterns +/+ "test_pattern.scd").load;
// Create score by using the pattern with the synthdef
score = pattern.(\piano2).asScore();

// 3. Render as 16-bit WAV
score.recordNRT(
    outputFilePath: out_path,
    sampleRate: 44100,
    headerFormat: "WAV",
    sampleFormat: "int16", // This forces compatibility with aplay
    options: ServerOptions.new.numOutputBusChannels_(2),
    action: { "Export Complete. You can now run aplay.".postln; 0.exit; }
);