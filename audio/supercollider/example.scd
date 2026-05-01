var out_path = "OUTPATH".getenv; // Grabs the path from the terminal
var score, pattern;

("./common/define.scd").loadRelative;
pattern = (~absPathPatterns +/+ "test_pattern.scd").load;
// pattern = Pseq(("./patterns/test_pattern.scd").loadRelative);

score = pattern.asScore();

// 3. Render as 16-bit WAV
score.recordNRT(
    outputFilePath: out_path,
    sampleRate: 44100,
    headerFormat: "WAV",
    sampleFormat: "int16", // This forces compatibility with aplay
    options: ServerOptions.new.numOutputBusChannels_(2),
    action: { "Export Complete. You can now run aplay.".postln; 0.exit; }
);