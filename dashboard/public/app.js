document.addEventListener('DOMContentLoaded', () => {
    fetchHistory();
});

const terminal = document.getElementById('terminal-output');
const statusIndicator = document.getElementById('connection-status');
const buttons = document.querySelectorAll('.btn');

function setButtonsState(disabled) {
    buttons.forEach(btn => btn.disabled = disabled);
}

function runAction(target) {
    // UI setup
    setButtonsState(true);
    terminal.innerHTML = '';
    statusIndicator.textContent = 'Running...';
    statusIndicator.className = 'status-indicator running';

    // Start SSE stream
    const eventSource = new EventSource(`/api/execute?target=${target}`);

    eventSource.onmessage = (event) => {
        const line = document.createElement('div');
        line.className = 'terminal-line';
        
        let text = event.data;
        
        // Basic highlighting
        if (text.includes('Signature INVALID') || text.includes('SECURE BOOT FAILED') || text.includes('[ERROR]')) {
            line.classList.add('highlight-error');
        } else if (text.includes('Signature VALID') || text.includes('Firmware boot OK')) {
            line.classList.add('highlight-success');
        }
        
        line.textContent = text;
        terminal.appendChild(line);
        
        // Auto-scroll
        terminal.scrollTop = terminal.scrollHeight;
    };

    eventSource.onerror = (error) => {
        console.error('SSE Error:', error);
        eventSource.close();
        finishExecution();
    };

    // Custom close event sent from server
    eventSource.addEventListener('close', () => {
        eventSource.close();
        finishExecution();
    });
}

function finishExecution() {
    setButtonsState(false);
    statusIndicator.textContent = 'Idle';
    statusIndicator.className = 'status-indicator';
    
    // Refresh history after a short delay to allow file writing
    setTimeout(fetchHistory, 500);
}

function fetchHistory() {
    fetch('/api/history')
        .then(res => res.json())
        .then(data => {
            const tbody = document.getElementById('history-body');
            tbody.innerHTML = '';
            
            if (data.history.length === 0) {
                tbody.innerHTML = '<tr><td colspan="5" style="text-align: center; color: var(--text-muted);">No execution history found. Run an attack to populate.</td></tr>';
                return;
            }

            data.history.forEach(item => {
                const tr = document.createElement('tr');
                
                const defenseBadge = item.defense.toUpperCase() === 'PASS' 
                    ? '<span class="badge badge-pass">PASS</span>'
                    : '<span class="badge badge-fail">FAIL</span>';

                tr.innerHTML = `
                    <td style="font-family: var(--font-mono); font-size: 0.85rem;">${item.timestamp}</td>
                    <td><strong>${item.action}</strong></td>
                    <td style="font-family: var(--font-mono);">${item.expected}</td>
                    <td style="font-family: var(--font-mono);">${item.actual}</td>
                    <td>${defenseBadge}</td>
                `;
                tbody.appendChild(tr);
            });
        })
        .catch(err => console.error('Failed to fetch history:', err));
}
