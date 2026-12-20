# Zigma Free

<p>
  <a href="https://github.com/bultza/zigma-spark-980-free/releases/latest">
    <img src="https://img.shields.io/github/v/release/bultza/zigma-spark-980-free?style=flat-square&amp;color=success" alt="Latest release">
  </a>
  <a href="https://github.com/bultza/zigma-spark-980-free/releases">
    <img src="https://img.shields.io/github/downloads/bultza/zigma-spark-980-free/total?style=flat-square&amp;color=blue" alt="Release downloads">
  </a>
</p>

In August 2026, Zigma Spark-980 owners around the world reported losing Wi-Fi connectivity. During the investigation, we captured a command delivered through the cloud service that disables the Wi-Fi on the robot (an auto destruct command!). A similar loss of app control affected the Redmond RV-R670S in October, when we found expired TLS certificates on the service's HTTPS endpoints. To regain control of our robots, we investigated the firmware and found a way to get shell access. [Skip to how we got access](hack/HISTORY.md) if you’re here for the hack.

If you just want to install it on your Zigma (or a supported Redmond, Puron, RoboJet, ABIR/iHub or OKAMI model), go directly to the [Installation Manual](installer/README.md).

The Zigma Spark-980 is a robot vacuum cleaner that uses a LiDAR laser scanner to map your home and navigate as it cleans. It returns to its charging dock on its own and was originally controlled through a mobile app that relied on the manufacturer's cloud service.

I started building Zigma Free to get my robot back under my control and make it easier to use. More than anything, I wanted it to clean my house every day on its own again.

With Zigma Free, you can control the vacuum from a web browser on your local network, over SSH, or through a Telegram bot when you're away from home. Everyday control works independently of the manufacturer's cloud. On supported navigation profiles, the live LiDAR view shows what the robot's laser scanner detects.

Daily cleaning schedules run on the robot's own clock, so they work even without Wi-Fi. If the robot loses track of time after being powered off, set the clock again so cleaning starts at the right time.

![Zigma Free desktop dashboard showing the robot controls and map](images/zigma-free-dashboard-desktop.png)

## Model compatibility

SSH access and Zigma Free feature support depend on the exact firmware variant, not just the model name. Check the [variant dossiers](robot-variants/README.md) for supported features and known limitations.

### Supported models
- **Zigma Spark-980** - Support for multiple firmware and hardware variants; see the [variant dossiers](robot-variants/README.md).
- **Puron PR10** - Working in two different software variants (see Issues [03](https://github.com/bultza/zigma-spark-980-free/issues/3) and [01a](robot-variants/puron-issue01a.md))
- **RoboJet X-One** - Working in one software variant (See Issue 08)
- **OKAMI U100 Plus** - Working in one software variant (See Issue 09)
- **RoboJet X-Style** - Support is implemented for the Issue 16 firmware, but active position/heading and saved-map restoration are still unavailable. Beta testers welcome; see the [variant dossier](robot-variants/robojet-x-style-issue16.md).
- **ABIR X8 / iHub X8** - The ABIR X8 is sold as **iHub X8 in Argentina**. The Issue 40 owner reports successful installation, cold boot, cleaning and docking; see the [Argentina variant dossier](robot-variants/abir-x8-issue40.md). The [Issue 64 variant](robot-variants/ihub-x8-issue64.md) has a different native pair and is catalogued with strict startup checks; Full on its original hardware remains unverified. The [Issue 12 variant](robot-variants/abir-x8-issue12.md) also uses different firmware.
- **Redmond RV-R670S** - The exact Issue 50 firmware is catalogued after a verified NOR backup; SSH was reported by the owner. Full installation on Redmond hardware still needs a tester. See the [firmware dossier](robot-variants/redmond-rv-r670s-issue50.md).

### Potentially compatible models
- **Redmond RV-R650S** - It has no LiDAR; SSH access remains a possibility to investigate.
- **[Honor Choice R2](https://shop.mts.ru/product/robot-pylesos-honor-choice-r2-belyj/specs)** - I need beta testers so please try the installer and report with an issue!

## Features

The web interface and control software run on the robot itself. The original navigation software still handles driving and cleaning. Telegram is optional and requires an internet connection.

- Run weekly cleaning schedules locally using cron.
- Synchronize the clock using NTP, with a configurable server in Settings.
- Start, pause, or resume cleaning, or send the robot back to its dock from SSH, web or Telegram.
- View the current map, manage protected saved-map copies, and see live LiDAR readings where the firmware profile supports them.
- Adjust voice volume and manage voice prompts.
- In current source, control [Y-pattern mopping and Do not disturb](docs/notes/WET_CLEANING.md#y-pattern-mopping-and-do-not-disturb-issue-36) from the Home card with any accessory. Y-pattern applies only when mopping with the water tank; see the linked component requirements and variant validation.
- Access the robot over SSH or control it remotely through Telegram.
- Make it play music :-D

![Animated demo of the Zigma Free web interface](images/video_usage.gif)

## Zigma Spark-980 hardware
During the investigation I used three robots with different software versions and flash partition layouts. I call these combinations "variants". Even similar hardware can require a different kernel or flash configuration. We also learnt the hard way that variants can have different firmware on the chassis PCB: installing an incompatible Linux firmware can leave the main processor (AM580) unable to control the chassis MCU (AM380) correctly.

The robot has two main PCBs. The **AM580 main logic board** runs Linux, and the **AM380 chassis controller board** handles low-level chassis control.

![Hardware connections between AM580, AM380, LiDAR and peripherals; GPIO in orange, UART in blue and SPI in purple](docs/hardware-connections.svg)

- **Processor and RAM:** Amicro AM580 (`amicro,am580`) and 64 MiB of DRAM.
- **Storage:** 32 MiB (256 Mbit) of Macronix SPI NOR flash, identified as MX25L25635F/MX25L25645G.
- **Wi-Fi:** 2.4 GHz Wi-Fi via SDIO. The original robots use the Realtek `8189fs` driver. Other hardware variants use `8723ds`, including the [Issue 04 variant](robot-variants/zigma-spark-980-issue04.md).
- **UART:** The main board exposes a 3.3 V TTL serial console at 115200 baud, 8N1, with no flow control. The stock software takes over the console during boot.

![Both sides of the AM580 main logic board and AM380 chassis controller board](images/zigma-spark-980-boards.jpg)

*AM580 main logic board in the top row and AM380 chassis controller board in the bottom row. Top views are on the left and bottom views on the right.*

## How to install

> [!WARNING]
> Installing Zigma Free can leave your robot unable to boot or operate. The risk appears low on supported firmwares as long as you follow the guide, but a mistake or a power interruption at the wrong time can still brick the robot. Check your firmware, keep the robot powered during installation, and stop if the wizard cannot verify the flash backup. If the NOR backup fails, you can try again. It is strange to fail 3 times in a row but it can happen. Proceed only if you are prepared to recover the robot.

On a Windows or Linux computer with Python 3.10 or later, download and extract the [latest release package](https://github.com/bultza/zigma-spark-980-free/releases). Then follow the detailed instructions from here: [Install Zigma Free](installer/README.md)

> [!WARNING]
> Building from source is an advanced option. For most users, we recommend the release package above. If you want to build it yourself, follow the [manual build instructions](src/README.md).

## Instructions and troubleshooting

See [Instructions and troubleshooting](USAGE.md) for how to use your brand new robot, how to add SSH public keys after installation and recover access if you move house or lose your old computer.

## How we discovered access

We started with the UART console. It let us watch the robot boot, but the factory debug server took over the serial port before we could get a shell. So we wired a Raspberry Pi Pico to the SPI flash, read the memory, and modified the writable partition to start the robot's built-in SSH server.

Later, we worked out how to unlock the UART console and found an easier way to get SSH without opening the robot. The factory Wi-Fi pairing process could download and run a script from a computer on the local network. Once we had shell access, we captured the cloud command that deleted the robot's Wi-Fi settings. We called it the “auto-destruct” command.

[How we hacked it](hack/HISTORY.md) tells the full story, from the wires on the bench to local control.

![Raspberry Pi Pico wired to the Spark-980 main logic board to read its SPI flash](images/zigma_NOR_Memory_dump_messy.jpg)

## Plan for the future

The long-term goal is to replace the factory operating system and proprietary binaries with an open-source software stack that can run the robot independently.

The table tracks the main factory executables and their replacement status in Zigma Free local mode.

| Factory executable | What it does | Status |
| --- | --- | --- |
| ~~`ygclient`~~ | Sets up Wi-Fi and cloud registration, translates commands and telemetry, publishes maps and cleaning history, and handles cloud updates. Its replacement needs to cover the local functions that the rest of the robot expects. | Replaced in local mode by the Zigma Free agent and network services. |
| `wifi_app_server_grit` | Interprets high-level commands and forwards them to the navigation process. It also handles settings, voice prompts, and reports about robot state and maps. | Still in use. |
| `demo_rplidar` | Runs the HOSLAM navigation stack. It processes LiDAR scans, builds maps, estimates the robot's position, and handles navigation and calibration. | Still in use. |
| ~~`daemon`~~ | Monitors and restarts factory processes and coordinates recovery and reboot operations. | Replaced in local mode by the Zigma Free supervisor. |
| `upgrade380` | Updates the firmware on the AM380 chassis controller. | Replacement pending. |
| `factory_mode` | Provides factory test and service functions. It also participates in factory update handling. | Replacement pending. |
| `rescue` | Provides a factory recovery path that the supervisor can launch. It also participates in factory update handling. | Replacement pending. |

Zigma Free disables both factory executables (ygclient and daemon) in local mode.

The Linux boot stack is a separate part of the roadmap. It includes U-Boot, the kernel, the device tree, and the Buildroot userspace. The AM380 controller also has its own firmware, separate from the Linux executables. Replacing that firmware requires documenting how the controller talks to the main board and validating the resulting motor and sensor behavior on the robot.

The plan is to replace components in stages and test cleaning, mapping, docking, and recovery after each major change.

## Extra Guides
- [Hacking documentation](hack/README.md) provides a reading guide to the investigation, access tools and original boot capture.
- [Manual hack](hack/MANUAL-HACK.md) explains how to enable and verify SSH access on your own robot.

## Community projects

- [Zigma Spark Free Android app](https://github.com/zugr09/zigma-spark-free-app) by [zugr09](https://github.com/zugr09) is a community-developed Android client for controlling robots running Zigma Free. [Download the latest APK](https://github.com/zugr09/zigma-spark-free-app/releases/latest/download/zigma-spark-free-app.apk), or see its repository for features and setup instructions. The app is optional; you can also use the web interface directly.

## License

Zigma Free's original software is available under the [MIT License](LICENSE). Third-party components retain their own licences. See the notices for [cJSON](src/robot/vendor/cjson/LICENSE) and [Mbed TLS](src/robot/vendor/mbedtls/LICENSE). New deployment archives also include the [third-party notices](src/robot/vendor/notices/README.md) for musl, the GCC runtime, and the Telegram transport and CA bundle.

See [robot variant dossiers](robot-variants/README.md) for firmware identities, flash layouts, memory contracts and compatibility.
