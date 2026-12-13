# Smart Switchboard (ESP32 + RainMaker + Google Home)
By Frugal Bench: YouTube @FrugalBench, Instagram @frugalbench

Control up to 8 lights and fans from your phone and Google Home with an ESP32 and a relay board.
The wall switches keep working (wire each circuit two-way).

## You need
- ESP32 dev board (about ₹400)
- 4-channel relay module, optocoupler type (about ₹200)
- 5 V supply module for inside the box, a fuse and fuse holder, jumper wires

## Steps
1. Arduino IDE > Boards Manager > install **esp32 by Espressif**.
2. Open `SmartSwitchboard/SmartSwitchboard.ino`. Change `PAIRING_CODE` to your own, and set the circuit names and pins.
3. Tools > Board: **ESP32 Dev Module**. Tools > Partition Scheme: **RainMaker 4MB**. Upload.
4. Open Serial Monitor (115200). Open the link it prints: that's your QR code.
5. Phone: **ESP RainMaker** app > Add device > scan > pick your 2.4 GHz Wi-Fi.
6. Google Home > + > Works with Google > **ESP RainMaker** > sign in with the same account.

Reset: hold BOOT 3 s to forget Wi-Fi, 10 s for a full reset.

## "Device disconnected" when pairing?
New ESP32 cores only allow pairing security 2, which needs a key made from the pairing code.
Passing the plain code (as many examples do) makes the phone disconnect. This sketch makes the key on the board, so it just works.

## Safety
Mains voltage can kill. MCB off before touching any wire, a fuse on the supply, relays rated for your load.
Lights and fans only: no geysers, ACs, heaters or motors. If you're unsure, get an electrician for the mains part.
