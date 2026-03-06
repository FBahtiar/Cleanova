from flask import Flask, request, jsonify
from flask_cors import CORS
import pickle
import numpy as np
import pandas as pd
from datetime import datetime
import os  # <--- TAMBAHKAN INI

app = Flask(__name__)
CORS(app)

# --- VARIABEL GLOBAL ---
latest_data = {
    "timestamp": "-",
    "ph": 0,
    "tds": 0,
    "turbidity": 0,
    "status": "Menunggu Data...",
    "confidence": 0
}

# --- 1. MEMUAT MODEL DENGAN PATH YANG BENAR ---
print("Sistem Starting...")
print("Mencari lokasi file model...")

# Dapatkan direktori tempat file Python ini berada
BASE_DIR = os.path.dirname(os.path.abspath(__file__))

# Gabungkan nama file dengan direktori tersebut
model_path = os.path.join(BASE_DIR, 'random_forest_ecozone.pkl')
encoder_path = os.path.join(BASE_DIR, 'label_encoder.pkl')

print(f"Lokasi script: {BASE_DIR}")
print(f"Mencari model di: {model_path}")

try:
    # Gunakan variabel path (model_path) bukan nama file langsung
    with open(model_path, 'rb') as model_file:
        model = pickle.load(model_file)
    print("✅ Model berhasil dimuat.")

    with open(encoder_path, 'rb') as encoder_file:
        encoder = pickle.load(encoder_file)
    print("✅ Encoder berhasil dimuat.")

except FileNotFoundError as e:
    print(f"❌ Error: File tidak ditemukan di path: {e}")
    import sys
    sys.exit()

# ... (Sisa kode endpoint tetap sama seperti sebelumnya) ...

# --- 2. ENDPOINT UNTUK ARDUINO (POST) ---
@app.route('/sensor-data', methods=['POST'])
def receive_sensor_data():
    """
    Menerima data mentah dari ESP32, melakukan prediksi,
    dan menyimpan hasilnya ke variabel global.
    """
    global latest_data
    
    try:
        # Ambil data JSON dari Arduino
        content = request.json
        ph = float(content.get('ph'))
        tds = float(content.get('tds'))
        turbidity = float(content.get('turbidity'))

        print(f"[{datetime.now().strftime('%H:%M:%S')}] Data Diterima -> pH: {ph}, TDS: {tds}, Turbidity: {turbidity}")

        # --- PROSES PREDIKSI ---
        # PENTING: Urutan fitur harus SAMA PERSIS saat training: [TDS, Turbidity, pH]
        # Cek kembali kode training Anda: X = df[['TDS (mg/L)', 'Turbidity (NTU)', 'pH']]
        input_features = np.array([[tds, turbidity, ph]])
        
        # Prediksi (hasilnya adalah array angka, misal [0] atau [1])
        prediction_encoded = model.predict(input_features)
        
        # Mengambil probabilitas (confidence score)
        prediction_proba = model.predict_proba(input_features)
        confidence = np.max(prediction_proba)

        # Dekode hasil: 0 -> 'Aman', 1 -> 'Bahaya' (tergantung hasil training encoder Anda)
        prediction_label = encoder.inverse_transform(prediction_encoded)[0]

        # Update data global
        latest_data = {
            "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
            "ph": round(ph, 2),
            "tds": round(tds, 0),
            "turbidity": round(turbidity, 1),
            "status": prediction_label,
            "confidence": round(confidence * 100, 2)
        }

        # Kirim balasan konfirmasi singkat ke Arduino
        return jsonify({"message": "Data diterima dan diproses", "status": prediction_label}), 200

    except Exception as e:
        print(f"Error saat memproses data: {e}")
        return jsonify({"error": str(e)}), 500

# --- 3. ENDPOINT UNTUK HTML (GET) ---
@app.route('/get-data', methods=['GET'])
def get_latest_data():
    """
    Memberikan data terakhir kepada website (HTML) saat diminta.
    """
    return jsonify(latest_data)

# --- 4. MENJALANKAN SERVER ---
if __name__ == '__main__':
    print("\n🚀 Server Flask Berjalan!")
    # Ubah port menjadi 5001
    print("Endpoint untuk Arduino: POST http://<IP_KOMPUTER_ANDA>:5001/sensor-data")
    print("Endpoint untuk HTML   : GET  http://<IP_KOMPUTER_ANDA>:5001/get-data")
    
    app.run(host='0.0.0.0', port=5001, debug=True)