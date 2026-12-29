# Publishing Dusk Panel

1. Confirm the MIT license and attribution, check the project name and review
   the source and screenshot for private information. Publish only the
   duskpanel project. Keep the parent workspace and local settings private.
2. Run bin/test in a clean checkout. Test preview, keep and rollback on a real
   panel with a working recovery path. Record OS, architecture and tool versions.
3. Create an empty GitHub repository called duskpanel. Push the reviewed source
   from this directory. Check GitHub Actions on the default branch.
4. Create a GitHub pre-release with tag v0.2.0-beta.1. Describe tested hardware
   and known limitations from the README. GitHub provides source archives.
   Label any extra binary packages with their architecture and include checksums.
5. Collect feedback before a stable release. For Omarchy packaging, propose a
   separate recipe in omacom/omarchy-pkgs after discussing it with maintainers.
