// Alethea Dashboard Logic

const API_BASE = 'http://localhost:8080';
let pollInterval: number | null = null;

// DOM Elements
const els = {
    status: document.getElementById('connection-status')!,
    cpu: document.getElementById('cpu')!,
    ram: document.getElementById('ram')!,
    disk: document.getElementById('disk')!,
    crawled: document.getElementById('crawled')!,
    indexed: document.getElementById('indexed')!,
    queue: document.getElementById('queue')!,
    engineStatus: document.getElementById('engine-status')!,
    btnCrawlStart: document.getElementById('btn-crawl-start')!,
    btnCrawlStop: document.getElementById('btn-crawl-stop')!,
    aiToggle: document.getElementById('ai-toggle') as HTMLInputElement,
    aiControls: document.getElementById('ai-controls')!,
    logWindow: document.getElementById('log-window')!
};

// Polling
async function fetchMetrics() {
    try {
        const response = await fetch(`${API_BASE}/metrics`);
        if (!response.ok) throw new Error('Failed to fetch');

        const data = await response.json();
        updateUI(data);
        setOnline(true);
    } catch (e) {
        setOnline(false);
        console.error(e);
    }
}

function updateUI(data: any) {
    els.crawled.innerText = data.crawled;
    els.indexed.innerText = data.indexed;
    els.ram.innerText = (data.ram_usage / 1024 / 1024).toFixed(2) + ' MB';
    els.cpu.innerText = data.cpu_usage.toFixed(1) + '%';
    els.disk.innerText = (data.disk_usage / 1024 / 1024).toFixed(2) + ' MB';
    els.queue.innerText = data.crawl_queue;

    if (data.is_crawling === true || data.is_crawling === "true") {
        els.engineStatus.innerText = "Crawling";
        els.engineStatus.style.color = "#4fc3f7";
    } else {
        els.engineStatus.innerText = "Idle";
        els.engineStatus.style.color = "#aaa";
    }
}

function setOnline(isOnline: boolean) {
    if (isOnline) {
        els.status.innerText = "Connected";
        els.status.className = "status online";
    } else {
        els.status.innerText = "Disconnected";
        els.status.className = "status offline";
    }
}

function addLog(msg: string) {
    const div = document.createElement('div');
    div.className = 'log-entry';
    div.innerText = `[${new Date().toLocaleTimeString()}] ${msg}`;
    els.logWindow.prepend(div);
}

// Event Listeners
els.btnCrawlStart.addEventListener('click', async () => {
    try {
        await fetch(`${API_BASE}/crawl/start`, { method: 'POST' });
        addLog("Sent Start Crawl command");
    } catch(e) { addLog("Error sending command"); }
});

els.btnCrawlStop.addEventListener('click', async () => {
    try {
        await fetch(`${API_BASE}/crawl/stop`, { method: 'POST' });
        addLog("Sent Stop Crawl command");
    } catch(e) { addLog("Error sending command"); }
});

els.aiToggle.addEventListener('change', (e) => {
    const checked = (e.target as HTMLInputElement).checked;
    els.aiControls.className = checked ? '' : 'hidden';
    addLog(`AI Layer ${checked ? 'Enabled' : 'Disabled'}`);
});

// Start
pollInterval = window.setInterval(fetchMetrics, 1000);
fetchMetrics();
