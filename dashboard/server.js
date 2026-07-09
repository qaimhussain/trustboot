const express = require('express');
const { spawn } = require('child_process');
const path = require('path');
const fs = require('fs');

const app = express();
const PORT = 3000;

// Serve static files from the public directory
app.use(express.static(path.join(__dirname, 'public')));

// Helper to determine the command based on OS (Windows needs WSL)
const isWin = process.platform === 'win32';
const makeCmd = isWin ? 'wsl' : 'make';
const getMakeArgs = (target) => isWin ? ['make', target] : [target];

// API: Get history from log file
app.get('/api/history', (req, res) => {
    const logPath = path.join(__dirname, '..', 'logs', 'attack_results.log');
    
    if (!fs.existsSync(logPath)) {
        return res.json({ history: [] });
    }

    try {
        const content = fs.readFileSync(logPath, 'utf8');
        const lines = content.trim().split('\n');
        
        const history = lines.map(line => {
            // [2026-07-10 12:05:22] Attack: corrupt       | Expected: REJECT  | Actual: REJECT  | Defense: PASS
            const match = line.match(/\[(.*?)\] Attack:\s+(.*?)\s+\|\s+Expected:\s+(.*?)\s+\|\s+Actual:\s+(.*?)\s+\|\s+Defense:\s+(.*)/);
            if (match) {
                return {
                    timestamp: match[1],
                    action: match[2].trim(),
                    expected: match[3].trim(),
                    actual: match[4].trim(),
                    defense: match[5].trim()
                };
            }
            return null;
        }).filter(item => item !== null);

        res.json({ history: history.reverse() }); // Newest first
    } catch (err) {
        console.error('Error reading log:', err);
        res.status(500).json({ error: 'Failed to read history log' });
    }
});

// API: Server-Sent Events for live terminal output
app.get('/api/execute', (req, res) => {
    const target = req.query.target;
    
    // Set headers for SSE
    res.setHeader('Content-Type', 'text/event-stream');
    res.setHeader('Cache-Control', 'no-cache');
    res.setHeader('Connection', 'keep-alive');

    // Valid targets
    const validTargets = ['run', 'attack-corrupt', 'attack-strip-sig', 'attack-swap-payload'];
    if (!validTargets.includes(target)) {
        res.write(`data: [ERROR] Invalid target: ${target}\n\n`);
        return res.end();
    }

    res.write(`data: [SYSTEM] Executing: make ${target}\n\n`);

    const cwd = path.join(__dirname, '..');
    const child = spawn(makeCmd, getMakeArgs(target), { cwd });

    child.stdout.on('data', (data) => {
        const lines = data.toString().split('\n');
        lines.forEach(line => {
            if (line.trim() !== '') {
                res.write(`data: ${line}\n\n`);
            }
        });
    });

    child.stderr.on('data', (data) => {
        const lines = data.toString().split('\n');
        lines.forEach(line => {
            if (line.trim() !== '') {
                res.write(`data: [STDERR] ${line}\n\n`);
            }
        });
    });

    child.on('close', (code) => {
        res.write(`data: [SYSTEM] Process exited with code ${code}\n\n`);
        res.write('event: close\ndata: end\n\n');
        res.end();
    });

    // Handle `make run` timeout: Legitimate boot runs infinitely in QEMU (idles).
    // The attacker targets are automatically timed out by `run_attacks.py`,
    // but `make run` needs to be killed manually so the dashboard doesn't hang.
    let timeoutId;
    if (target === 'run') {
        timeoutId = setTimeout(() => {
            res.write(`data: [SYSTEM] Legitimate boot complete (terminating emulator).\n\n`);
            // Kill process group if possible, or just kill the process
            if (!isWin) {
                try {
                    process.kill(child.pid, 'SIGTERM');
                } catch (e) {}
            } else {
                child.kill();
            }
        }, 4000); // 4 seconds is enough to see the boot output
    }

    req.on('close', () => {
        if (timeoutId) clearTimeout(timeoutId);
        child.kill();
    });
});

app.listen(PORT, () => {
    console.log(`Dashboard server running at http://localhost:${PORT}`);
});
