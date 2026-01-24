{
  description = "Swift Micro Compiler Dev Shell";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-25.05";
  };

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in
    {
      devShells.${system}.default = pkgs.mkShell {
        name = "Swift Micro Compiler";

        stdenv = pkgs.swift.stdenv;

        buildInputs = with pkgs; [
          gcc
          gnumake
          clang-tools
          flex
          bison

          distrobox

          # swift
          # sourcekit-lsp

          python314
        ];

        shellHook = ''
          # Check if distrobox is installed
          if ! command -v distrobox &> /dev/null; then
            echo "distrobox could not be found, please install it to use the Swift environment."
            return
          fi
          distrobox create -n swift -i swift:latest
          # distrobox enter swift
        '';
      };
    };
}
