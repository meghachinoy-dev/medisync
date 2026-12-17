# MediSync — Step-by-Step Setup Guide

---

## Part 1: Firebase Setup (5–10 minutes)

### Step 1: Create a Firebase Project

1. Go to [console.firebase.google.com](https://console.firebase.google.com)
2. Click **"Add project"** → Name it `medisync` → Continue
3. Disable Google Analytics (not needed) → **"Create project"**

### Step 2: Enable Realtime Database

1. In the left sidebar, click **"Build"** → **"Realtime Database"**
2. Click **"Create Database"**
3. Choose location: **"asia-south1 (Mumbai)"** for India
4. Start in **"Test mode"** (we'll add proper rules later)
5. Copy your database URL: `https://medisync-XXXXX-default-rtdb.asia-south1.firebasedatabase.app`

### Step 3: Enable Authentication (Email/Password)

MediSync is multi-user — each account has its own private dashboard, medicines,
logs, and hardware, so the app requires sign-in.

1. In the left sidebar, click **"Build"** → **"Authentication"**
2. Click **"Get started"** — this one-time step provisions Authentication and
   **can only be done here in the console** (there is no API to bootstrap it)
3. Open the **"Sign-in method"** tab → select **"Email/Password"**
4. Toggle **Enable** → **Save**

### Step 4: Get Firebase Config

1. Click the gear icon → **"Project settings"**
2. Scroll to **"Your apps"** → Click **"</>"** (Web app)
3. Register app name: `medisync-web` → Click **"Register app"**
4. Copy the `firebaseConfig` object values

### Step 5: Apply Security Rules

The rules in `firebase/database.rules.json` isolate each user's data under
`/users/{uid}/…` — a signed-in user can only read and write their own subtree,
and unauthenticated access is denied.

**Option A — Firebase Console:**
1. In Realtime Database, click **"Rules"** tab
2. Replace the content with the contents of `firebase/database.rules.json`
3. Click **"Publish"**

**Option B — Firebase CLI (from the repo root, reproducible):**
```bash
npm install            # installs firebase-tools (first time only)
npx firebase login     # one-time browser sign-in
npm run deploy:rules   # deploys firebase/database.rules.json
```
`firebase.json` and `.firebaserc` are already committed and point at the rules
file and project `medisync-120311`.

### Step 6: Get Database Secret (for NodeMCU)

1. **Project settings** → **"Service accounts"** tab
2. Click **"Database secrets"** → Show → Copy the legacy secret

> The legacy secret authenticates the NodeMCU as an admin, which **bypasses the
> security rules** — that's how the device writes into its owner's
> `/users/{uid}/…` subtree while the rules keep other users out.

---

## Part 2: React App Setup (5 minutes)

### Step 1: Install Node.js

Download and install Node.js 18+ from [nodejs.org](https://nodejs.org)

Verify: `node --version` should show v18 or higher.

### Step 2: Install Dependencies

```bash
cd medisync/app
npm install
```

This installs React, Firebase SDK, Recharts, React Router.

### Step 3: Configure Environment Variables

```bash
cp .env.example .env
```

Edit `.env` with your Firebase credentials:

```env
REACT_APP_FIREBASE_API_KEY=AIzaSy...
REACT_APP_FIREBASE_AUTH_DOMAIN=medisync-xxxxx.firebaseapp.com
REACT_APP_FIREBASE_DATABASE_URL=https://medisync-xxxxx-default-rtdb.asia-south1.firebasedatabase.app
REACT_APP_FIREBASE_PROJECT_ID=medisync-xxxxx
REACT_APP_FIREBASE_STORAGE_BUCKET=medisync-xxxxx.appspot.com
REACT_APP_FIREBASE_MESSAGING_SENDER_ID=123456789012
REACT_APP_FIREBASE_APP_ID=1:123456789012:web:abcdef123456
```

### Step 4: Start the App

```bash
npm start
```

Opens at `http://localhost:3000`. If `.env` is not configured, it runs in Demo Mode with sample data (which skips login entirely).

### Step 5: Create Your Account

With a real `.env`, the app opens on a **login screen**.

1. Click **"Sign up"**, enter your name, email, and a password (6+ characters)
2. You'll land on your own empty dashboard
3. **Note your account's UID** — you'll need it for the hardware in Part 4.
   Find it in Firebase Console → **Authentication** → **Users** → copy the
   **User UID** of the account you just created.

Every account is fully isolated: medicines, logs, schedule, and hardware all
live under `/users/{your-uid}/…`.

### Step 6: Build for Production (optional)

```bash
npm run build
```

Produces optimised files in `app/build/` ready for deployment to Netlify, Vercel, or GitHub Pages.

---

## Part 3: Hardware Assembly

### Step 1: Mechanical Assembly (ED-CDA-01)

Build the unit to the drawings in [`../cad/`](../cad/), following the assembly
sequence in the technical description PDF there:

1. Fit the four 4040 pillars on the bottom plate, then the top plate.
2. Mount the rest plate (servo mounting plate, with the 6 drop holes).
3. Fix each SG90 below the plate with 2 screws and couple its nylon disc.
   **Fit each disc at 0° with a pocket under the tube.** See
   [`mechanism.md`](mechanism.md) for why this matters.
4. Fit the six SS316 tubes in their holders, about 0.5 mm above the discs.
5. Fit the tray, then the drawer with its guide, handle and stopper.
6. Mount the LCD and the two LEDs on the front panel. Stick the
   breadboard to the bottom plate.
7. Close the panels and fit the six M12 filling knobs.

### Step 2: Electronics Wiring

For a full step-by-step breadboard walkthrough (rail setup, assembly order, flash
ritual, smoke test), see [`build_guide.md`](build_guide.md). The complete pin
reference table is in [`circuit_diagram.md`](circuit_diagram.md).

Key points:
- Power servos from external 5V 3A supply, NOT from NodeMCU
- Connect all GNDs together (NodeMCU + external supply)
- Add 100µF capacitor on 5V rail near servos
- The LCD is the only I2C device (D1=SCL, D2=SDA). There is no DS3231 RTC and no IR sensor: the time comes from NTP over WiFi, and A0 is left unconnected
- Power the LCD backpack from NodeMCU **3V3**, not 5V — the I2C bus must stay at 3.3V (ESP8266 pins are not 5V-tolerant)
- Buzzer is on **D0 (GPIO16)** via an NPN transistor; all 6 servo signals are on D3–D8

### Step 3: Test Each Servo

Upload this minimal test sketch to verify each servo works before the full firmware.
**Run it with the discs removed.** With a disc and capsules fitted, the
out-and-back sweep drops two capsules.

```cpp
#include <Servo.h>
Servo s;
void setup() { s.attach(14, 500, 2400); }  // Change pin per servo; 500–2400 µs = full 0–180°
void loop() { s.write(180); delay(1000); s.write(0); delay(1000); }
```

### Step 4: Verify I2C Devices

Run the I2C scanner (in `docs/circuit_diagram.md`) to confirm the LCD (0x27) is detected. It should be the only device.

---

## Part 4: Firmware Setup (15–20 minutes)

### Step 1: Install Arduino IDE

Download Arduino IDE 2.x from [arduino.cc/en/software](https://www.arduino.cc/en/software)

### Step 2: Add ESP8266 Board Support

1. Open Arduino IDE → **File** → **Preferences**
2. Add to "Additional boards manager URLs":
   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. **Tools** → **Board** → **Boards Manager** → Search "esp8266" → Install

### Step 3: Install Required Libraries

**Tools → Manage Libraries**, install each:
- Firebase ESP8266 Client (by Mobizt) — v4.4.0+
- RTClib (by Adafruit) — v2.1.1+
- LiquidCrystal I2C (by Frank de Brabander) — v1.1.2+
- ArduinoJson (by Benoit Blanchon) — v6.21.0+

### Step 4: Configure `config.h`

Copy `firmware/medisync_firmware/config.example.h` to `config.h` in the same folder, then open `config.h` and fill in:

```cpp
#define WIFI_SSID     "YourWiFiName"
#define WIFI_PASSWORD "YourWiFiPassword"
#define FIREBASE_HOST "medisync-xxxxx-default-rtdb.asia-south1.firebasedatabase.app"
#define FIREBASE_AUTH "your-database-legacy-secret"
#define DEVICE_ID     "MEDISYNC-001"

// The Firebase Auth UID of the account that owns THIS dispenser (from Part 2,
// Step 5). The device reads/writes only under /users/<this-uid>/…
#define FIREBASE_OWNER_UID "paste-your-account-uid-here"
```

> **Important:** `FIREBASE_OWNER_UID` must exactly match the UID of the account
> you sign in with on the web app. If it doesn't, the dispenser and the app will
> be reading/writing different subtrees — the device will dispense but nothing
> will appear in your dashboard (and vice versa). `config.h` is gitignored, so
> this value (like your WiFi password and DB secret) stays on your machine only.

### Step 5: Select Board & Port

1. **Tools** → **Board** → **ESP8266 Boards** → **NodeMCU 1.0 (ESP-12E Module)**
2. **Tools** → **Port** → Select the COM port for your NodeMCU (e.g. COM3 on Windows, /dev/ttyUSB0 on Linux)
3. **Tools** → **Upload Speed** → 115200
4. **Tools** → **Flash Size** → 4MB (FS:2MB, OTA:~1019KB)

### Step 6: Flash Firmware

1. Open `firmware/medisync_firmware/medisync_firmware.ino` in Arduino IDE
2. Click the **Upload** button (right arrow)
3. Wait for "Done uploading" message

> **Note**: Disconnect the servo 4, 5 and 6 signal wires (D3, D4, D8) before flashing. Reconnect after upload. Keep Tools → Flash Mode on **DIO**.

### Step 7: Monitor Serial Output

**Tools → Serial Monitor** → Baud rate: 115200

You should see:
```
[MediSync] Booting v2.1.4
[LCD] Initialised
[Servo] All 6 servos initialised at 0°
[RTC] DS3231 not found ... will use NTP   (expected: no RTC in this build)
[WiFi] Connecting to YourWiFiName
[WiFi] Connected, IP: 192.168.1.x
[Firebase] Initialised
[AI] Rules loaded: 0
[Firebase] Schedule loaded, entries: 5
[Main] Setup complete — entering main loop
```

---

## Part 5: Adding Medicines (React App)

1. Open the app at `http://localhost:3000` and **sign in** with your account
2. Click **"Medicines"** in the sidebar
3. Click **"+ Add Medicine"**
4. Fill in: Name, Dosage, capsule size (diameter × length, mm), then accept the recommended tube or pick another, Days, Times. Each dose time drops one capsule from that tube.
5. Click **"Save Medicine"**

The app writes to Firebase. Within 30 seconds, the NodeMCU polls Firebase and loads the new schedule. You'll see "Schedule loaded, entries: X" in the serial monitor.

---

## Troubleshooting

| Problem | Solution |
|---|---|
| App shows "Demo Mode" | No `.env` file or wrong DATABASE_URL — check `.env` |
| Signup fails: "Email/password sign-in is not enabled" | Enable it in Firebase Console → Authentication → Sign-in method (Part 1, Step 3) |
| App shows "Firebase denied access" / `permission_denied` | Deploy the security rules (`npm run deploy:rules` or paste in console) and make sure you're signed in |
| Device dispenses but nothing shows in the app | `FIREBASE_OWNER_UID` in `config.h` doesn't match your account's UID — fix it and re-flash |
| LCD shows nothing | Check I2C address with scanner; try 0x3F instead of 0x27 |
| Wrong time / doses never fire | The clock comes from NTP, so WiFi must be up; look for `[NTP] Time synced (IST)` in Serial Monitor |
| Servo twitches on boot | Add 100µF cap on 5V rail; external power supply needed |
| Firebase `getJSON` fails | Check FIREBASE_HOST (no `https://`), check legacy secret |
| NodeMCU resets repeatedly | Watchdog timer — check for blocking code in loop() |
| Tube count wrong after refilling | Press **Refilled (7)** on that tube in Hardware Monitor |
| WiFi won't connect | Check SSID/password; NodeMCU only supports 2.4GHz WiFi |
