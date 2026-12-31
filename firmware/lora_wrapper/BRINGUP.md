# LoRa32 V3 bring-up: phone app and Flipper on one MeshCore radio

## What is known before you start

| | State |
|---|---|
| Firmware compiles and links for the Heltec V3 | Yes, see [BUILD-LOG.txt](BUILD-LOG.txt) |
| UART framing, mirror, inject and hold frames | Tested on a computer with simulated UARTs (`test/run.sh`) |
| Who sees which message, including echoes of each side's sends | Tested on a computer with MeshCore's own code and a simulated radio (`test/run.sh`) |
| How the phone app displays an echoed Flipper send | **Unverified** |
| Boot, OLED, BLE pairing, phone app | **Unverified** |
| LoRa send and receive | **Unverified** |
| UART links to the real ESP32 boards | **Unverified** |
| BLE, LoRa and both UARTs together | **Unverified** |

Signal wiring is unchanged: follow `hardware/plan-lora-single/`. Flipper pin 1 powers all
three boards. Never plug USB into a board while it is seated on the perfboard.

You need a second MeshCore node on the same radio settings for steps 4 to 7.

## 1. Flash

1. Connect the 915 MHz antenna. Never let this board transmit without it.
2. Lift the LoRa board out of its socket. Do not power it from USB and the Flipper
   together.
3. Connect the LoRa board's own USB-C to a computer and flash:

   ```bash
   esptool.py --chip esp32s3 -p <PORT> -b 460800 write_flash 0x0 firmware/artifacts/lora_wrapper_meshcore_merged.bin
   ```

   Or build and flash in one step: `firmware/lora_wrapper/build.sh -t upload --upload-port <PORT>`.
4. If the board ever ran Meshtastic or other firmware, run
   `esptool.py --chip esp32s3 -p <PORT> erase_flash` first. That erases any MeshCore
   identity on it.

- [ ] The OLED shows the MeshCore screen, then `Pin:` with six digits.
- [ ] A serial monitor at 115200 on that USB port shows no reboot loop.

## 2. Pair the phone app (LoRa board alone, still on USB)

1. In the MeshCore app, scan and pick `MeshCore-<name>`. Do not pick `FlipperLoRa-A` or
   `FlipperLoRa-B`. Those are the ESP32 boards, not MeshCore devices.
2. Enter the PIN from the OLED. It is random at every boot unless you set one in the app.
3. In the app's radio settings, check the frequency preset. The firmware starts on
   USA/Canada (910.525 MHz, BW 62.5, SF7, CR5). Pick the preset for your region if it is
   different. Every node must match.

- [ ] The app connects, and the OLED shows `< Connected >`.
- [ ] The app lists the `Public` channel.
- [ ] Contacts, channel and name settings work, and survive a reboot.

If pairing fails after a reflash, forget the device in the phone's Bluetooth settings.

## 3. Connect the Flipper side

1. Unplug the LoRa board's USB-C and seat it in its socket.
2. Plug the perfboard into the Flipper and turn on 5V on GPIO.
3. Open LoRa RF Suite on the Flipper, then **Live Inbox / Log**.

- [ ] The LoRa board boots from Flipper power and stays up when it transmits. If it
      reboots on transmit, suspect the 5V supply.

## 4. Receive: both sides get every message

With the phone connected, send 10 numbered messages on Public from the second node.

- [ ] The phone shows all 10.
- [ ] The Flipper log shows all 10, once each, as `[LoRa] sender: message`.

Close the app, send 10 more, then reopen it.

- [ ] The Flipper shows them as they arrive.
- [ ] The phone gets all 10 when it reconnects. This is the check that the mirror takes
      nothing from the app's queue.

Send on a private channel, and send a direct message.

- [ ] The phone shows both. The Flipper shows neither.

## 5. Send from each side

Use **Text via LoRa** on the Flipper.

- [ ] The second node receives it on Public as `<this node's name>: text`.
- [ ] It works with the phone connected, and with the phone away.
- [ ] Text sent through ESP32-S3 B's Bluetooth also arrives.
- [ ] The phone app stays connected and shows no error.

- [ ] The phone app shows each of these sends once, on Public, from this node's own name.
      Note whether it looks like a received message and whether the phone notifies.
- [ ] Flipper sends made while the phone was away appear when it reconnects.

Now send on Public from the phone.

- [ ] The second node receives it, and the phone shows it once.
- [ ] The Flipper log shows it once, as `[LoRa] <this node's name>: text`.
- [ ] A phone message on a private channel does not appear on the Flipper.

An echo means the message was queued for the radio, not that anyone received it.

`(not sent: radio busy)` means too many packets were waiting. `(not sent: no Public
channel)` means Public was deleted in the app. MeshCore limits a message to 160 bytes
including the node name, so very long texts lose their end.

## 6. Radio hold

Start **Survey: Dual Wi-Fi+BLE** on the Flipper, then send from the phone and from the
Flipper.

- [ ] The survey pauses for each LoRa transmit and starts again by itself.
- [ ] It also pauses for a send made on the phone, which A cannot know about in advance.

## 7. BLE and LoRa together

For at least 15 minutes, keep the phone connected and the survey running, and send from
the phone, the Flipper and the second node, sometimes at the same moment.

- [ ] The phone does not disconnect. Each transmit blocks the main loop for at least
      40 ms.
- [ ] No message is missing on the phone or the Flipper. Compare the counts.
- [ ] No reboot.
- [ ] With a logic analyser on LoRa GPIO4 or GPIO6: the hold frame ends at least 40 ms
      before the transmit starts.

If the phone drops, or messages go missing only while the survey runs, note which, and
try a longer hold (`coord_radio.cpp`) before changing anything else.

## Debug output

On its own USB port at 115200, the LoRa board prints `TAP: mirror N bytes` and
`TAP: inject from node N, ...`, never the message text. If the port shows `TAP: mirror`
but the Flipper stays blank, the fault is on the UART link or in A, not in the radio.

The perfboard has one 5 V net, so do not plug that cable in while the board is seated: it
would feed the other boards and the Flipper's pin 1. The port can be read only with the
board lifted out, which shows the boot log but not the UART links.
