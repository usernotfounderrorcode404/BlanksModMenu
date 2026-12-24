# Blanks Mod Menu

A hacker-style cheat menu for Geometry Dash. Press **F1** to open it.

The menu has three tabs (Gameplay, Player, Visuals) and 27 features. See [about.md](about.md) for the full list.

## Build

```sh
geode build
```

## Release

1. Push a commit to GitHub. The workflow in `.github/workflows/multi-platform.yml` builds the mod for all platforms.
2. Open the latest run in the **Actions** tab and download the **Build Output** artifact.
3. Create a new GitHub release with a version tag like `v2.2.0`.
4. Upload `kingblank.blanksmodmenu.geode` to that release as an asset.
5. Submit the release download link on the Geode index:
   - CLI: `geode index login`, then `geode index mods create`
   - or the website: <https://geode-sdk.org/me>

Do not replace the `.geode` file in an existing release. Make a new release for each version.

## Developer

KingBlank
