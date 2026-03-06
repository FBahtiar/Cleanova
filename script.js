// ========== KONFIGURASI BACKEND ==========
const API_URL = 'http://127.0.0.1:5001/get-data';

// ========== ELEMENT DOM ==========
const elements = {
    ph: document.getElementById('live-ph'),
    tds: document.getElementById('live-tds'),
    turbidity: document.getElementById('live-turbidity'),
    time: document.getElementById('live-time'),
    analysis: document.getElementById('live-analysis-text'),
    compliance: document.getElementById('live-compliance'),
    confidence: document.getElementById('live-confidence'),
    confidenceFill: document.getElementById('confidence-fill'),
    connectionText: document.getElementById('connection-text'),
    statusDot: document.getElementById('status-dot'),
    simResult: document.getElementById('sim-result')
};

// ========== FUNGSI FETCH DATA ==========
async function fetchSensorData() {
    try {
        const response = await fetch(API_URL, {
            method: 'GET',
            headers: {
                'Content-Type': 'application/json',
            },
        });
        
        if (!response.ok) {
            throw new Error('Network response was not ok');
        }

        const data = await response.json();

        // Update UI dengan data dari Python
        // CATATAN: Kunci JSON memiliki spasi di akhir sesuai kode Python
        updateDashboard({
            ph: data['ph '] ?? 0,
            tds: data['tds '] ?? 0,
            turbidity: data['turbidity '] ?? 0,
            timestamp: data['timestamp '] ?? '-',
            status: data['status '] ?? 'Menunggu Data...',
            confidence: data['confidence '] ?? 0
        });

        setConnectionStatus(true);

    } catch (error) {
        console.error('Gagal mengambil data:', error);
        setConnectionStatus(false);
    }
}

// ========== UPDATE DASHBOARD ==========
function updateDashboard(data) {
    elements.ph.textContent = data.ph;
    elements.tds.textContent = data.tds;
    elements.turbidity.textContent = data.turbidity;
    elements.time.textContent = data.timestamp;
    elements.analysis.textContent = `Status Prediksi: ${data.status}`;
    elements.confidence.textContent = data.confidence;
    elements.confidenceFill.style.width = `${data.confidence}%`;

    // Update Status Indicator
    elements.compliance.className = 'status-indicator';
    const statusLower = data.status.toLowerCase();
    
    if (statusLower.includes('aman') || statusLower.includes('memenuhi')) {
        elements.compliance.textContent = '✅ Memenuhi Syarat';
        elements.compliance.classList.add('status-good');
    } else if (statusLower.includes('menunggu')) {
        elements.compliance.textContent = '⏳ Menunggu Data';
        elements.compliance.classList.add('status-wait');
    } else {
        elements.compliance.textContent = '❌ Tidak Memenuhi Syarat';
        elements.compliance.classList.add('status-bad');
    }
}

// ========== STATUS KONEKSI ==========
function setConnectionStatus(isOnline) {
    if (isOnline) {
        elements.connectionText.textContent = 'Online';
        elements.statusDot.className = 'status-dot online';
    } else {
        elements.connectionText.textContent = 'Offline (Cek Server Python)';
        elements.statusDot.className = 'status-dot offline';
    }
}

// ========== SIMULASI MANUAL ==========
function runSimulation() {
    const simPh = document.getElementById('sim-ph').value;
    const simTds = document.getElementById('sim-tds').value;
    const simTurb = document.getElementById('sim-turb').value;

    // Logika sederhana untuk simulasi (bisa disesuaikan dengan model AI)
    let status = 'Memenuhi Syarat';
    let confidence = 85;

    // Contoh logika threshold
    if (simPh < 6.5 || simPh > 8.5) {
        status = 'Tidak Memenuhi Syarat';
        confidence = 92;
    }
    if (simTds > 500) {
        status = 'Tidak Memenuhi Syarat';
        confidence = 88;
    }
    if (simTurb > 25) {
        status = 'Tidak Memenuhi Syarat';
        confidence = 90;
    }

    elements.simResult.className = 'status-indicator';
    if (status === 'Memenuhi Syarat') {
        elements.simResult.textContent = '✅ ' + status;
        elements.simResult.classList.add('status-good');
    } else {
        elements.simResult.textContent = '❌ ' + status;
        elements.simResult.classList.add('status-bad');
    }
}

// ========== FILTER KOMPONEN ==========
function filterComponents(category) {
    const cards = document.querySelectorAll('.component-card');
    const buttons = document.querySelectorAll('.filter-btn');

    // Update active button
    buttons.forEach(btn => btn.classList.remove('active'));
    event.target.classList.add('active');

    // Filter cards
    cards.forEach(card => {
        if (category === 'all' || card.dataset.category === category) {
            card.style.display = 'block';
        } else {
            card.style.display = 'none';
        }
    });
}

// ========== INITIALIZATION ==========
// Fetch data pertama kali saat load
fetchSensorData();

// Polling setiap 2 detik untuk update real-time
setInterval(fetchSensorData, 2000);

// Smooth scroll untuk navigation
document.querySelectorAll('nav a').forEach(anchor => {
    anchor.addEventListener('click', function(e) {
        e.preventDefault();
        const targetId = this.getAttribute('href');
        const targetElement = document.querySelector(targetId);
        if (targetElement) {
            targetElement.scrollIntoView({
                behavior: 'smooth',
                block: 'start'
            });
        }
    });
});

console.log('🌿 EcoZone Dashboard Loaded Successfully!');
console.log('📡 Connecting to backend at:', API_URL);