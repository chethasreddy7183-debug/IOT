// Firebase configuration using the Database URL
const firebaseConfig = {
  databaseURL: "https://industry-eb3a1-default-rtdb.firebaseio.com",
  projectId: "industry-eb3a1"
};

// Initialize Firebase
try {
  firebase.initializeApp(firebaseConfig);
} catch (error) {
  console.error("Firebase initialization error:", error);
}

const db = firebase.database();

// DOM Elements
const elTemp1 = document.getElementById('val-temp1');
const elTemp2 = document.getElementById('val-temp2');
const elAvgTemp = document.getElementById('val-avgtemp');
const elHumidity = document.getElementById('val-humidity');
const elBuzzer = document.getElementById('val-buzzer');
const buzzerCard = document.getElementById('buzzer-card');

const statusDot = document.getElementById('connection-status');
const statusText = document.getElementById('status-text');

// Reference to your sensor data path matching the ESP8266 code
const sensorRef = db.ref('Sensor');

// Listen for real-time changes
sensorRef.on('value', (snapshot) => {
  const data = snapshot.val();
  
  if (data) {
    // Update connection status
    statusDot.className = 'dot connected';
    statusText.textContent = 'Connected & Syncing';

    // Update values safely (check if undefined/null to avoid errors)
    if (data.Temp1 !== undefined) elTemp1.textContent = Number(data.Temp1).toFixed(1);
    if (data.Temp2 !== undefined) elTemp2.textContent = Number(data.Temp2).toFixed(1);
    if (data.AvgTemp !== undefined) elAvgTemp.textContent = Number(data.AvgTemp).toFixed(1);
    if (data.Humidity !== undefined) elHumidity.textContent = Number(data.Humidity).toFixed(1);

    // Update Buzzer logic and apply CSS animations
    if (data.Buzzer !== undefined) {
      if (data.Buzzer === true || data.Buzzer === "ON" || data.Buzzer === 1) {
        elBuzzer.textContent = "ON";
        buzzerCard.className = "card glass buzzer-card buzzer-on";
      } else {
        elBuzzer.textContent = "OFF";
        buzzerCard.className = "card glass buzzer-card buzzer-off";
      }
    }
  } else {
    // No data yet or path is empty
    console.warn("No data found at /Sensor path");
    statusText.textContent = 'Waiting for ESP8266 Data...';
  }
}, (error) => {
  // Handle permission errors or connection drops
  console.error("Firebase Error:", error);
  statusDot.className = 'dot disconnected';
  
  if(error.message && error.message.includes("permission_denied")) {
     statusText.textContent = 'Permission Denied';
     alert("⚠️ Cannot read from Firebase.\n\nPlease go to Firebase Console -> Realtime Database -> Rules, and set `.read` to `true`.");
  } else {
     statusText.textContent = 'Disconnected';
  }
});
