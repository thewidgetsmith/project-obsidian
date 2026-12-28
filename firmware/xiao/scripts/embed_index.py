# PlatformIO's ESP-IDF build script compiles the project component's sources
# itself (SCons) and picks up the .S file CMake reports as a generated source
# of __idf_src (from EMBED_TXTFILES in src/CMakeLists.txt), but it never
# registers a node to generate that .S for the project target (see
# espressif32/builder/frameworks/espidf.py: the project target is excluded
# from framework_components_map). Generate the assembly here with the same
# script IDF uses; the platform's compile node then builds it into the elf.
import os

from SCons.Script import Import

Import("env")

framework_dir = env.PioPlatform().get_package_dir("framework-espidf")
cmake_bin = os.path.join(
    env.PioPlatform().get_package_dir("tool-cmake"), "bin", "cmake"
)
env.Command(
    os.path.join("$BUILD_DIR", "index.html.S"),
    os.path.join("$PROJECT_DIR", "web", "index.html"),
    env.VerboseAction(
        '"%s" -DDATA_FILE=$SOURCE -DSOURCE_FILE=$TARGET -DFILE_TYPE=TEXT -P "%s"'
        % (
            cmake_bin,
            os.path.join(
                framework_dir, "tools", "cmake", "scripts", "data_file_embed_asm.cmake"
            ),
        ),
        "Generating assembly for $TARGET",
    ),
)
