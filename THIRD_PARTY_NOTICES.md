# Third-party notices and corresponding source
dvd.filterbank is an independent project. The project source is licensed under GNU AGPL v3 only (LICENSE). Source code and build scripts for the exact build are available in this repository at the commit recorded in SOURCE.txt.

## Build dependency
JUCE Framework 8.0.6 (Raw Material Software Limited and its contributors), using the AGPLv3 licensing option.
* Source: https://github.com/juce-framework/JUCE/tree/8.0.6
* Licence and third-party notices: https://github.com/juce-framework/JUCE/blob/8.0.6/LICENSE.md

The pinned JUCE tree includes the VST3 SDK and other third-party code, with their own license notices. The build package includes the upstream licence and SDK notices where available. To reproduce the binary, fetch the exact project commit, run CMake with the included CMakeLists.txt, and build the dvd_filter_VST3 target in Release configuration. CMake retrieves the exact pinned JUCE source and its bundled dependencies. The complete corresponding source is available without charge via the project and pinned upstream links above.

No vendor affiliation or endorsement is implied. Third-party trademarks remain their respective owners' property.
