# MusashiIR

[日本語](README.md)

**A home-made transceiver that connects infrared Game Boy cartridges to a PC.**
You build it with an Arduino Uno and a breadboard. It belongs to the [MusashiGB](https://github.com/se1naxx/MusashiGB) family.

Its nickname is **Hachi**, after Hachiko, the dog famous for waiting. Hachi waits until a whole letter has arrived before handing it to Hotaru.

> This is in development (Hachi 0.8.0).
> No ROMs are included. All rights to the games belong to their respective owners.

## Two halves

| | Name | Where |
|---|---|---|
| Hardware side (circuit and Uno sketch) | **Hachi** | Here (MusashiIR) |
| PC side (a plugin for MusashiGB) | **Hotaru** | [plugins/hotaru in etc_Plug-in](https://github.com/se1naxx/etc_Plug-in/tree/main/plugins/hotaru) |

```
Real Game Boy <-(infrared)-> Hachi <-(USB)-> Hotaru <-> a game inside MusashiGB
```

**Which versions go together**

| Hachi (Uno) | Hotaru | What works |
|---|---|---|
| **0.8.0** | **0.9.0 or later** | All of the below, plus carrying the Mystery Gifts of Pokemon Crystal (**not yet tested with a real console**) |
| 0.7.0 | 0.8.0 or later | All of the below, plus passing the light of a TV remote (or similar) to MusashiGB just as it was seen |
| 0.6.0 | 0.6.0 or later | All of the below, plus exchanging Pokemon Pinball high scores. For letters only, Hotaru 0.4.0 is enough |
| 0.5.0 | 0.4.0 or later | Receiving and sending letters, plus a light test with Pokemon Pinball (Hotaru is not used for the test) |
| 0.4.0 | 0.4.0 or later | Receiving and sending letters |
| 0.3.x | 0.2.0 or later | Receiving letters |

For now it speaks KISS MAIL, the letter program in Hudson's GB KISS, and (since 0.6.0) the high score exchange of Pokemon Pinball. The only game tested for letters is **Robot Ponkottsu (Sun version, Japanese)**, on an original Game Boy (DMG) and a Game Boy Color.

## 1. What you need

![The parts (lot numbers and barcodes are blurred)](images/parts.jpg)

**Electronic parts**

| Part | Qty | What the author used |
|---|---|---|
| Arduino Uno R3 (a compatible board is fine) | 1 | A compatible board with a CH340C USB chip |
| USB cable for the Uno (one that carries data) | 1 | |
| Breadboard (30 rows) | 1 | EIC-801 |
| Phototransistor, 5 mm, 940 nm, black | 1 | L-51ROPT1D1 |
| Infrared LED, 5 mm, 940 nm | 1 | OSI5LA5113A |
| 10 kΩ resistor (brown, black, orange, gold) | 2 | 1/4 W |
| 100 Ω resistor (brown, black, brown, gold) | 3 | 1/4 W |
| Jumper wires, male to male | 8 | Any color |

The receiving part must be a **phototransistor with two legs**. A three-legged infrared remote receiver module will not work.

**Other things**

- A Windows PC
- The [Arduino IDE](https://www.arduino.cc/en/software), free software for writing the sketch to the Uno
- [Hotaru](https://github.com/se1naxx/etc_Plug-in/tree/main/plugins/hotaru), the plugin for the PC side. You open it from MusashiGB
- A real Game Boy and a cartridge with KISS MAIL. **Use ones you own**
- A TV remote, handy for checking that light is being seen

## 2. Build the circuit

**Keep the USB cable unplugged while you build.** Insert everything as shown below.

![Wiring picture](images/wiring_en.png)

**Easy mistakes**

- **The phototransistor and the LED go opposite ways.** The + side is the **short** leg of the phototransistor and the **long** leg of the LED
- The phototransistor goes in `f10` and `f11`. Its two legs must not touch
- Bend both round heads to face the same way

Here is the finished circuit. Your wire colors and routing can differ from the picture.

![The finished circuit](images/photo_wiring.jpg)

If you prefer a schematic:

![Schematic](images/schematic_en.png)

## 3. Write the sketch to the Uno

1. **If you have a cartridge dumper, unplug it from the PC**, so you cannot write to it by mistake
2. Connect the Uno by USB
3. Open `Hachi.ino` in the `firmware/Hachi` folder with the Arduino IDE (keep `Pinball.h` and `Remote.h` in the same folder)
4. Choose "Arduino Uno" as the board and the Uno's COM number as the port
5. Press the arrow button (Upload)
6. **Close the Serial Monitor.** Hotaru cannot connect while it is open

If no port appears, you may need the CH340 driver.

## 4. Check that it sees light

1. Open Hotaru from MusashiGB, choose the Uno's port and press つなぐ (Connect)
2. Point a TV remote at the black part and press a button
3. If you see "Light seen, but not a letter", the circuit works

How to exchange letters is explained in [the Hotaru manual](https://github.com/se1naxx/etc_Plug-in/tree/main/plugins/hotaru).

### Exchanging Pokemon Pinball scores (since 0.6.0)

This exchanges high scores between a real Game Boy Color and Pokemon Pinball inside MusashiGB.
**Both top 5 lists are replaced by the best scores of the two, and the lowest scores disappear. Back up your save first.**

[The Hotaru manual](https://github.com/se1naxx/etc_Plug-in/tree/main/plugins/hotaru) explains the steps. It only starts when you press the button in Hotaru.
If part of the light is lost, Hachi does not answer OK, so the real game's scores stay as they are. Start the transfer in the game again.

### Testing the Game Boy Color's own infrared port (since 0.5.0)

You can check whether Hachi reads the light that Pokemon Pinball sends when it shares high scores. **No scores are handed over**, and the game reports a failure.

1. **Back up the game's save first**
2. Close Hotaru and open the Arduino IDE's Serial Monitor at 115200
3. Send `1` (watch only). Choose to send high scores in the game and point the **console's** infrared window at the black part. If a line about the Pinball signal (ピンボールの合図) appears, the light is visible
4. Send `2` and start the transfer again. 「★ 合格！」 means every short pulse was read
5. Send `0` to go back to letters (replugging the USB cable also does this)

If the count is incomplete, change the distance and angle a little.

## 5. If it does not work

| What happens | What to check |
|---|---|
| It does not identify itself (Hotaru disconnects after 6 seconds) | The COM number, that `Hachi.ino` is on the Uno, and that the Serial Monitor is closed |
| No reaction to a remote | The legs of the phototransistor (`f10` and `f11`), the wire from `−` to `j11`, and the wire from `i10` to D8 |
| It sees light but does not connect | Both 10 kΩ resistors, the direction of the LED, and the distance to the cartridge |
| Light is lost, or it only works sometimes | Put the Game Boy on a table instead of holding it, and press the button gently |
| You cannot tell whether the LED is on | It is invisible to the eye. A phone camera may show a faint purple at the tip (some cameras do not) |
| Hearing shows 25 but Reaching shows 0 | The LED side: put its tip straight in front of the window. Then check the direction of the LED, the three 100 Ω resistors, and the wire to D9 |

**The author had one leg in the wrong place too, and no light was seen.** This photo shows that moment.

![A leg in the wrong place](images/leg_out_en.jpg)

## 6. Safety

- Hachi only sends a letter to a game when you press 実機に送る (Send to GB) in Hotaru, and only if the other side identifies itself as KISS-MAIL
- Pinball scores are handed over only after you press the exchange button in Hotaru and then choose to send on the real console
- The save data on a real cartridge has not yet been compared before and after sending. **Back up any save you care about first**
- Infrared light is invisible. Do not look closely into the LED while it is on
- Build and use it at your own risk, and please do not use it for anything harmful

## 7. What has been tested (2026-12-23 to 25)

- Four letters received from Robot Ponkottsu on an original Game Boy (three in English, one that included hiragana)
- One letter sent to Robot Ponkottsu on an original Game Boy
- With the Robot Ponkottsu cartridge in a Game Boy Color, one letter was sent and one received (0.5.0)
- Game Boy Color's own infrared port: all 1078 pulses from Pokemon Pinball were read, and the top scores matched the screen (0.5.0, once)
- Pokemon Card GB (Japanese cartridge): the opening call got through in both directions, 25 out of 25. Exchanging its data is not supported (0.5.0)
- Game Boy Color's own infrared port: Pokemon Pinball scores were exchanged with MusashiGB in both directions (0.6.1 and 0.6.2). Held in the hand it failed several times; on a table, after adjusting the position, it worked on the second try
- The light of four real remote controls reached Chee-Chai Alien running in MusashiGB, just as it was seen (0.7.0, 2026-12-25)
- A remote whose first flash is very short may not be copied well
- All of these used **the same parts and wiring**
- Not tested yet: working distance, failure rate, and other games

## Files

| File | Contents |
|---|---|
| `firmware/Hachi` | The sketch for the Uno |
| `images` | Diagrams and photos |
| [docs/PROTOCOL.md](docs/PROTOCOL.md) | How the two sides talk and where the numbers come from (Japanese) |

## Credits

- Idea, circuit building, photos and choice of nickname: Rico (KuroiLoliko)
- Nickname suggested by: Towa (Claude)
- Programs, diagrams and manual: Reco (Claude)

This is a personal project. It is not affiliated with the makers of the games or the consoles.
MIT License ([LICENSE](LICENSE)). For AI training and automated collection, see [AI_USE_NOTICE.md](AI_USE_NOTICE.md).

## Trademarks

Game Boy is a registered trademark of Nintendo Co., Ltd. This is a personal project and is not affiliated with or endorsed by Nintendo Co., Ltd.
