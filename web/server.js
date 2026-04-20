const express = require('express');
const { spawn } = require('child_process');
const fs = require('fs');
const path = require('path');
const os = require('os');

const app = express();
const PORT = 3000;

app.use(express.static(__dirname));
app.use(express.json());

// Resolve compiler path
const COMPILER_EXE = path.join(__dirname, '..', 'minicc.exe');

app.post('/api/compile', (req, res) => {
    const code = req.body.code;
    
    if (!code) {
        return res.json({ success: false, error: 'No code provided' });
    }

    if (!fs.existsSync(COMPILER_EXE)) {
        return res.json({ 
            success: false, 
            error: 'Compiler executable (minicc.exe) not found. Please build the project first by running build.bat in the root folder.' 
        });
    }

    // Create a temporary file
    const tmpFile = path.join(os.tmpdir(), `minicc_test_${Date.now()}.c`);
    fs.writeFileSync(tmpFile, code);

    // Run the compiler
    const compiler = spawn(COMPILER_EXE, [tmpFile, '--all']);
    
    let output = '';
    let errorOutput = '';

    compiler.stdout.on('data', (data) => {
        output += data.toString();
    });

    compiler.stderr.on('data', (data) => {
        errorOutput += data.toString();
    });

    compiler.on('close', (code) => {
        // Cleanup temp file
        try { fs.unlinkSync(tmpFile); } catch (e) {}

        // Even on parsing error, the compiler outputs useful info to stdout
        const combinedOutput = output + (errorOutput ? '\n--- STDERR ---\n' + errorOutput : '');
        
        // We consider it a "server success" capable of parsing output
        res.json({
            success: true,
            exitCode: code,
            output: combinedOutput
        });
    });
    
    compiler.on('error', (err) => {
        // Failed to spawn process
        try { fs.unlinkSync(tmpFile); } catch (e) {}
        res.json({
            success: false,
            error: 'Failed to start compiler process: ' + err.message
        });
    });
});

app.listen(PORT, () => {
    console.log(`\n========================================`);
    console.log(`🚀 Mini C Compiler Web UI`);
    console.log(`========================================\n`);
    console.log(`Server running at: http://localhost:${PORT}`);
    console.log(`Press Ctrl+C to stop.`);
});
