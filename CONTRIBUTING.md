# Contributing

LeonidaCord tracks a GTA VI session launched through Vodka and publishes it to Discord. Start with [How it works](documentation/how-it-works.md) to find the companion, Vodka integration, and optional VISE add-on.

For a bug report, run `<Vodka>\bin\leonidacord-doctor.exe`, choose **Create report ZIP**, review the archive, and attach it to a [GitHub issue](https://github.com/Nagz06/LeonidaCord/issues/new/choose). Include Windows, Vodka, GTA VI, VISE, and LeonidaCord versions when available.

## Development

Build the complete package using [Building LeonidaCord](documentation/building-and-testing.md). Test against a disposable Vodka installation. Before submitting a change, describe the user-visible result and the checks you ran.

Keep the companion independent from VISE so base presence continues when gameplay sampling is unavailable. Use Vodka's native mod integration and keep startup failures contained to LeonidaCord.
