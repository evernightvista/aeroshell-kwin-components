{
  description = "AeroShell KWin Components on Nix";
  inputs = {
    nixpkgs.url = "https://channels.nixos.org/nixos-unstable/nixexprs.tar.zst";
    flake-utils.url = "github:numtide/flake-utils";
  };
  outputs =
    {
      self,
      nixpkgs,
      flake-utils,
    }:
    flake-utils.lib.eachDefaultSystem (
      system:
      let
        pkgs = import nixpkgs { inherit system; };
      in
      {
        devShells.default = pkgs.mkShell {
          inputsFrom = [ pkgs.kdePackages.kwin ];

          nativeBuildInputs = with pkgs; [
            kdePackages.wrapQtAppsHook
          ];

          packages = with pkgs; [
            cmake
            ninja
            clang-tools
            gdb
            kdePackages.extra-cmake-modules
            kdePackages.qtbase
            kdePackages.qttools
            kdePackages.qtwayland
            kdePackages.kwin
          ];
        };
      }
    );
}
