# Emotion_Share

Two lamps for a couple or loved ones. Press the button to choose a feeling, and **both** lamps glow in its colour, wherever they are.

```
 button -> ESP32 A <--> AWS IoT (shadow) <--> ESP32 B <- button
              |               |                  |
           RGB LED       PC viewer            RGB LED
```

| Feeling | Colour |
|---|---|
| love | red |
| miss you | purple |
| happy | yellow |
| calm | green |
| sad | blue |
| need a hug | pink |

- **Short press:** next feeling. It is sent 1.5 seconds after the last press.
- **Hold 1 second:** both lamps off.
- The feeling is kept in the AWS shadow, so a lamp that was off gets it when it reconnects.
- Each lamp pings every 5 seconds. The on-board LED is on while the partner's lamp is online, and goes off after 3 missed pings.

Change the feelings and colours in `include/config.h`, and the pins in `include/board_devkit.h` or `include/board_c3.h`.

## Wiring

| Part | ESP32 DevKit | ESP32-C3 |
|---|---|---|
| Button (already on the board: BOOT) | GPIO 0 | GPIO 9 |
| RGB LED red, through 220 Ω | GPIO 25 | GPIO 3 |
| RGB LED green, through 220 Ω | GPIO 26 | GPIO 4 |
| RGB LED blue, through 220 Ω | GPIO 27 | GPIO 5 |
| RGB LED long leg (common cathode) | GND | GND |
| "Partner online" LED (already on the board) | GPIO 2 | GPIO 8 |

## AWS setup

1. **Policy:** AWS IoT > Security > Policies > Create policy. Allow Connect for client IDs `emotion-*`, and Publish, Receive and Subscribe for `emotion_share/*` and `$aws/things/emotion_share/shadow/*`. The policy file itself is not kept in Git.
2. **Thing:** create one thing named exactly `emotion_share` with an **unnamed (classic) shadow**. Both lamps share it.
3. **Certificate:** auto-generate one, attach the policy, make sure it is active, and download the certificate and private key.
4. **Endpoint:** copy it from Connect > Domain configurations.

The lamps and the viewer can use the same certificate. Keep the private key private.

## Lamps

1. Copy `include/secrets.example.h` to `include/secrets.h`. Fill in the Wi-Fi, endpoint, certificate and private key.
2. Open the folder in VS Code with PlatformIO and upload **esp32_devkit** to the DevKit and **esp32_c3** to the C3 (under PROJECT TASKS). Change the Wi-Fi details first if the second lamp is in another home.
3. In the serial monitor (115200) you should see `Connecting to AWS IoT... connected`.

## PC viewer

It shows the current feeling, which lamps are online and every ping.

```
cd viewer
pip install -r requirements.txt
python viewer.py --endpoint YOUR_ENDPOINT --cert certificate.pem.crt --key private.pem.key
```
