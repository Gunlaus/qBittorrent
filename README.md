# qBittorrent with Imagine

**Imagine is an optional redesigned desktop workspace in this fork of [qBittorrent](https://github.com/qbittorrent/qBittorrent).** It brings the priority transfer, queue, and torrent inspector into one view using live data from the client.

![Imagine workspace on Linux Qt showing the live priority transfer, transfer queue, and selection-driven inspector](docs/imagine-workspace.webp)

[Windows downloads](https://github.com/Gunlaus/qBittorrent/releases) · [Upstream qBittorrent](https://github.com/qbittorrent/qBittorrent)

## Choose your style

Open **Tools → Options → Behavior → Interface → Style**, select **Imagine**, and restart qBittorrent. Imagine is selected on a fresh profile. Pick **System** or **Fusion** and restart to return to the standard qBittorrent appearance and layout. Those styles can still load your own custom UI theme.

- **Priority transfer** shows the active download at the front of the queue, its live speeds, progress, and ETA. **Details** selects it for toolbar actions. Use **Stop**, **More actions**, or right-click the card to manage the transfer.
- **Transfer queue** starts with Name, Progress, and Size. The header menu lets you choose more columns.
- **Torrent details** shows the selected torrent's pieces, peer and seed information, tracker URLs, and file priorities in a right-hand inspector.

The **Add torrent** dialog keeps setup options beside the selectable file list and metadata. **Add from link** accepts magnet links, torrent URLs, and info hashes. **Preferences** uses a section sidebar that preserves the full qBittorrent settings.

## Run the Windows build

Extract the complete release ZIP and launch **`qbittorrent.exe`**. The portable release stores its settings in the bundled `profile` folder.

To open magnet links from your browser, go to **Tools → Options → Behavior → Magnet links** and click **Register for magnet links**. In Windows Default Apps, select **qBittorrent with Imagine** for **MAGNET**. If you move the portable folder, register it again from the new location.

## Build from source

The `imagine` branch is based on qBittorrent 5.3.1. Use the [upstream build instructions](https://github.com/qbittorrent/qBittorrent/wiki/Compilation) for your platform. The **Build Imagine Desktop for Windows** workflow builds the portable release. The embedded visual resources are in [`src/gui/imagine`](src/gui/imagine).

See [COPYING](COPYING) and the upstream source notices for licensing.
