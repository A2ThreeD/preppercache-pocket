# PrepperCache Pocket app packages

Copy a package subdirectory into this directory on the Pocket's microSD card.
For examples, see the project's `examples/apps/` directory. Open Applications
after mounting or reloading the SD card to discover the packages. The built-in
Notes, Flashlight, Mine Finder and Snake do not need this folder.

Each package is a directory with a `manifest.ini` file, for example:

```ini
api=1
name=Mine Finder Expert
engine=mine-finder
option=hard
```

Use a unique folder name of lowercase letters, numbers and interior hyphens,
up to 32 characters. Supported engines are `mine-finder` (options `easy`,
`normal`, `hard`) and `snake` (`slow`, `normal`, `fast`). Omit the
option for the engine default. These are data-only packages; executable
binaries and scripts are not supported. See the firmware guide for details.
