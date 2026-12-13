#!/usr/bin/env bash
# mayhem/build.sh — headless FreeCAD build (Base, App, Mesh, Points, Part, CAM, Import) instrumented with
# ASan+UBSan and SanitizerCoverage, then one libFuzzer binary + one -standalone reproducer per harness in
# mayhem/harnesses/; plus upstream's gtest suites in a separate normal-flags tree for mayhem/test.sh. Re-runnable and offline: every dependency comes from apt.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS
cd "$SRC"

B="$SRC/mayhem/build-fuzz"       # gitignored by mayhem/.gitignore
# Coverage instrumentation for the project code only when a sanitizer build is requested.
COV=""; [ -n "$SANITIZER_FLAGS" ] && COV="-fsanitize=fuzzer-no-link"
# UBSan's `null` check is relaxed for the project build only: zipios++ (BackBuffer::readChunk, used by
# every zip reader: 3MF, FCStd) binds `(*this)[0]` of an empty vector whenever it scans back to the
# start of a non-zip/truncated file, which fires on nearly every input. Real null dereferences still
# fault and ASan reports them. UBSan's `enum` check is relaxed too: the DXF reader stores every group
# code in `eDXFGroupCode_t` (dxf.cpp get_next_record), whose enumerators do not cover all valid DXF
# codes (1070, an extended-data integer, is outside its range), so it fires on ordinary DXF files such
# as upstream's own src/Mod/Test/TestData/DXFSample.dxf. The rest of UBSan and ASan stay on and halting.
RELAX=""; [ -n "$SANITIZER_FLAGS" ] && RELAX="-fno-sanitize=null,enum"
FLAGS="$SANITIZER_FLAGS $RELAX $COV $DEBUG_FLAGS -O1"

# The module set, shared by the sanitized fuzz build and the normal-flags test build below.
MODULES="-DBUILD_GUI=OFF -DFREECAD_QT_VERSION=6 -DFREECAD_USE_PCH=OFF \
  -DBUILD_FEM=OFF -DBUILD_ADDONMGR=OFF -DBUILD_BIM=OFF -DBUILD_DRAFT=OFF -DBUILD_HELP=OFF \
  -DBUILD_INSPECTION=OFF -DBUILD_MESH_PART=OFF -DBUILD_FLAT_MESH=OFF -DBUILD_OPENSCAD=OFF \
  -DBUILD_ASSEMBLY=OFF -DBUILD_PLOT=OFF -DBUILD_REVERSEENGINEERING=OFF -DBUILD_ROBOT=OFF \
  -DBUILD_SHOW=OFF -DBUILD_SPREADSHEET=OFF -DBUILD_START=OFF -DBUILD_TEST=OFF -DBUILD_MEASURE=OFF \
  -DBUILD_TECHDRAW=OFF -DBUILD_TUX=OFF -DBUILD_WEB=OFF -DBUILD_SURFACE=OFF -DBUILD_CAM=ON \
  -DBUILD_IMPORT=ON -DBUILD_PART_DESIGN=ON -DBUILD_SKETCHER=ON -DBUILD_IDF=OFF \
  -DBUILD_MATERIAL=ON -DBUILD_PART=ON -DBUILD_MESH=ON -DBUILD_POINTS=ON -DE57_RELEASE_LTO=OFF"

# (b) Upstream's own gtest suites (tests/src), built in a separate tree with the project's NORMAL flags
# (no sanitizers, no coverage) for mayhem/test.sh. Only the suites of modules this build compiles are
# built: Base, App, zipios++, Mesh, Points, Part, CAM, Material, Sketcher, PartDesign (their runners link
# the Sketcher/PartDesign App libraries, which ninja builds as dependencies). Not built: Gui
# (tests/src/Gui and Base's InventorBuilder Qt test need FreeCADGui, and BUILD_GUI is OFF).
T="$SRC/mayhem/build-test"       # gitignored by mayhem/.gitignore
TESTS="Base_tests_run App_tests_run Zipios_tests_run Mesh_tests_run Points_tests_run Part_tests_run CAM_tests_run Material_tests_run Sketcher_tests_run PartDesign_tests_run"
# Runtime files the suites read from the build tree: the Material libraries and models (Part::Feature
# looks up the default material on construction), Mesh's Python scripts (Mesh::Cube builds its mesh
# through them), Part's, Sketcher's and PartDesign's scripts (the PartDesign tests `import PartDesign,
# Sketcher`), and the Part, Material and PartDesign tests' data under tests/.
TESTDATA="MaterialLib MaterialModelLib AppearanceLib MaterialScripts MaterialToolsLib MaterialTestLib
  FluidMaterialLib PatternLib MachiningLib MaterialTestData MeshScripts PartScripts PartTestData
  SketcherScripts PartDesignScripts PartDesignTestData"
cmake -S "$SRC" -B "$T" -G Ninja -DCMAKE_BUILD_TYPE=None \
  -DCMAKE_C_FLAGS="-O1 ${COVERAGE_FLAGS:-}" -DCMAKE_CXX_FLAGS="-O1 ${COVERAGE_FLAGS:-}" \
  -DENABLE_DEVELOPER_TESTS=ON $MODULES
ninja -C "$T" -j"$MAYHEM_JOBS" $TESTS $TESTDATA

# (a) The sanitized, coverage-instrumented project build the harnesses link against.
cmake -S "$SRC" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=None \
  -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DENABLE_DEVELOPER_TESTS=OFF $MODULES -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
# CAM (Path: G-code) and Import (DXF reader) are built as single module targets; PartDesign and
# Sketcher are only switched on because CMake requires them for BUILD_IMPORT and are not compiled.
ninja -C "$B" -j"$MAYHEM_JOBS" FreeCADBase FreeCADApp Mesh Points Part Path Import

# Include paths and defines exactly as CMake compiles the Mesh and Points modules.
INC=$(python3 - "$B/compile_commands.json" <<'PY'
import json, shlex, sys
seen, out = set(), []
for e in json.load(open(sys.argv[1])):
    if not e["file"].endswith(("Mesh/App/Core/MeshIO.cpp", "Points/App/PointsAlgos.cpp", "Part/App/TopoShape.cpp", "CAM/App/Command.cpp", "Import/App/dxf/dxf.cpp")):
        continue
    args = shlex.split(e["command"])
    i = 0
    while i < len(args):
        a = args[i]
        if a in ("-isystem", "-I") and i + 1 < len(args):
            a = a + args[i + 1]; i += 1
        if a.startswith(("-I", "-isystem", "-D", "-std=")) and a not in seen:
            seen.add(a); out.append(a)
        i += 1
print(" ".join(shlex.quote(a) for a in out))
PY
)
PYLIBS=$(python3-config --embed --ldflags)
LIBS="$B/Mod/CAM/PathApp.so $B/Mod/Import/Import.so $B/Mod/Part/Part.so $B/Mod/Points/Points.so $B/Mod/Mesh/Mesh.so $B/lib/libFreeCADApp.so $B/lib/libFreeCADBase.so \
  -lTKBRep -lTKTopAlgo -lTKG3d -lTKG2d -lTKGeomBase -lTKMath -lTKernel -lxerces-c -lQt6Core $PYLIBS -Wl,-rpath,$B/lib:$B/Mod/Mesh:$B/Mod/Points:$B/Mod/Part:$B/Mod/Material:$B/Mod/CAM:$B/Mod/Import"

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$B/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"
OUT="$SRC/mayhem/out"            # gitignored by mayhem/.gitignore
mkdir -p "$OUT"
for h in "$SRC"/mayhem/harnesses/fuzz_*.cpp; do
  n=$(basename "$h" .cpp)
  eval "$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $INC -c \"$h\" -o \"$B/$n.o\""
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/$n.o" "$B/lsan_off.o" $LIBS -o "$OUT/$n"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/standalone_main.o" "$B/$n.o" "$B/lsan_off.o" $LIBS -o "$OUT/$n-standalone"
done

