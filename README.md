![WeatherStick: talking weather station for the M5Stack StickS3](docs/img/banner.jpg)

# WeatherStick

A weather station for the **M5Stack StickS3** that fits in your pocket and talks. It shows the weather with animated skies, warns you about the rain in the next two hours and looks 14 days ahead. Press the blue button and it reads the weather report aloud. Pick it up and it wakes; hold it the other way round and the picture turns with you.

No account or API key needed. The data comes from [Open-Meteo](https://open-meteo.com/).

**[Open the web installer](https://badwordz.github.io/WeatherStick/)** and flash it from Chrome or Edge.

## Screens

<p align="center">
  <img src="docs/img/now.png" width="32%" alt="Partly cloudy, 21 degrees"> <img src="docs/img/details.png" width="32%" alt="Wind, humidity, pressure, UV, rain and sun times"> <img src="docs/img/rain.png" width="32%" alt="Rain in 23 minutes, with a bar for every quarter of an hour">
  <img src="docs/img/hours.png" width="32%" alt="Temperature curve and rain chance for the next 24 hours"> <img src="docs/img/week.png" width="32%" alt="Seven days with icons, temperatures and rain chance"> <img src="docs/img/burn-advice.png" width="32%" alt="Burn advice with an animated fire">
  <img src="docs/img/storm.png" width="32%" alt="Thunderstorm with lightning"> <img src="docs/img/warnings.png" width="32%" alt="Warnings for wind gusts and thunder"> <img src="docs/img/night.png" width="32%" alt="Clear night with the real moon phase">
</p>

![Dutch, German, French and Chinese](docs/img/languages.png)

Rendered with the firmware's own drawing code and made-up weather. Not photos.

## Features

| | |
|---|---|
| **Now** | Temperature, feels like, high and low, with a moving scene: sun, clouds, rain, snow, fog, lightning, and at night the stars and the real phase of the moon |
| **Read aloud** | Press the blue button for the full report: now, today, wind, rain, warnings and tomorrow. The pages follow the voice |
| **Details** | Wind with a direction arrow, humidity, air pressure and trend, UV, rain today, sunrise and sunset |
| **Rain forecast** | The next two hours in steps of 15 minutes, with "Rain in 20 min" or "Rain, dry at 15:30" in plain words |
| **Next 24 hours** | Temperature curve, chance of rain, and day and night |
| **14 days** | A week per page, with animated icons |
| **Warnings** | Gusts, thunder, heat, frost, heavy rain, black ice and snow. The page only appears when there is something to warn about |
| **Burn advice** | Is this a good moment to light the wood stove? Based on wind, air quality, fog and air pressure, for now and the next three parts of the day |
| **Five languages** | English, Dutch, German, French and Chinese, on the screen, in the voice and on the setup page |
| **Automatic rotation** | The motion sensor turns the picture the right way up |
| **Battery** | The screen stays on for 30 seconds, then the stick sleeps. Movement or a button wakes it, and the last weather is on the screen at once |
| **USB power** | The screen stays on and the pages change by themselves. Dimmed between 23:00 and 7:00 |

## Hardware

Only an **M5Stack StickS3**. Everything WeatherStick uses is built in: screen, speaker, motion sensor, battery and Wi-Fi (2.4 GHz).

## Install

Open **https://badwordz.github.io/WeatherStick/** in Chrome or Edge on a computer and press Install.

You can also find WeatherStick on [M5Burner](https://burner.m5stack.com/firmwares?keyword=WeatherStick).

This replaces the firmware on your StickS3. You can always put the factory firmware back from M5Stack's website, [burner.m5stack.com](https://burner.m5stack.com/).

If the StickS3 isn't found, hold the reset button on the side for about 2 seconds until the green LED blinks. It is then in download mode. If the screen stays black after installing, press the power button once.

## First start

1. Scan the QR code on the screen with your phone. It joins the Wi-Fi network `WeatherStick-Setup`.
2. The setup page opens by itself. If it doesn't, go to `192.168.4.1`.
3. The page appears in the language of your phone; you can pick another one at the top. Choose your Wi-Fi network, type its password and the name of your town, and press **Save and restart**.

WeatherStick looks up the coordinates of your town. Is there another place with the same name? Fill in the exact coordinates on the same page.

## Controls

| Button | Action |
|---|---|
| Blue button on the front | read the weather report aloud; press again to stop |
| Hold the blue button for 3 seconds | setup |
| Side button | next page |
| Hold the side button | previous page |

## Settings

On USB power the setup page is also at `http://weatherstick.local`. The user name is `admin` and the password is the access code from the setup screen. You can change the language, Wi-Fi network, place, voice volume, waking on movement, changing pages automatically, and the access code.

In a bag or a moving car the stick keeps waking up. Turn off **Wake up when moved** to save the battery.

## Good to know

- Temperatures are in °C, wind in km/h and Beaufort.
- The voice needs internet: every sentence is sent as text to Google's free text-to-speech service, including the name of your place. See [THIRD_PARTY.md](THIRD_PARTY.md).
- Warnings and burn advice are WeatherStick's own estimate from forecast data, not an official warning. Follow your local authorities.

## Build it yourself

Arduino IDE 2.x or arduino-cli with **esp32 by Espressif Systems** 3.3.x and the libraries **M5Unified**, **M5GFX** (0.3.x) and **ArduinoJson** 7. Board **ESP32S3 Dev Module** with:

- USB CDC On Boot: Enabled, USB Mode: Hardware CDC and JTAG
- Flash Size: 8MB, Partition Scheme: 8M with spiffs, PSRAM: OPI PSRAM

Or with arduino-cli:

```
arduino-cli compile -b esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=hwcdc,FlashSize=8M,PartitionScheme=default_8MB,PSRAM=opi WeatherStick
```

`tests/langs.sh` checks that every text fits on the screen in every language. All texts are in `WeatherStick/lang.h`: corrections and new languages are welcome.

`tests/render.sh` and `tests/promo.sh` draw every page on a computer with the real drawing code, which is how the screenshots above were made.

## Related projects

- **[WeatherStation](https://github.com/Badwordz/WeatherStation)**: the big brother for the ESP32 Cheap Yellow Display, which WeatherStick is based on.
- **[StickWatch](https://github.com/Badwordz/StickWatch)**: smartwatch firmware for the same StickS3.
- **[NightStick](https://github.com/Badwordz/NightStick)**: Wi-Fi attack detector for the StickS3.
- **[StickOBD](https://github.com/Badwordz/StickOBD)**: OBD-II diagnostics for the StickS3.

Questions, ideas or something you built with it? Join the [Discord](https://discord.gg/crHrDhnBtG) or open an issue.

## License

MIT, see [LICENSE](LICENSE). Third-party parts are listed in [THIRD_PARTY.md](THIRD_PARTY.md). Weather data by [Open-Meteo](https://open-meteo.com/) (CC BY 4.0). Not affiliated with M5Stack or Google.
