# The GoogleTest host tests of the firmware logic, run in the check phase; installs the page renderer.
{
  lib,
  stdenv,
  cmake,
  gtest,
  version,
}:
stdenv.mkDerivation {
  pname = "bell-tower-host-tests";
  inherit version;

  src = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.unions [
      ../src
      ../test/host
    ];
  };

  nativeBuildInputs = [ cmake ];
  buildInputs = [ gtest ];

  cmakeDir = "../test/host";

  doCheck = true;

  meta = {
    description = "Host tests and page renderer of the bell tower firmware";
    license = lib.licenses.mit;
    mainProgram = "render_page";
  };
}
