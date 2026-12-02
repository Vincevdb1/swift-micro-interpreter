{
  description = "Swift Micro Interpreter Dev Shell";

  inputs = {
    nixpkgs.url = "github:nixos/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      system = "x86_64-linux";
      pkgs = import nixpkgs { inherit system; };
    in
    {
      devShells.${system}.default = pkgs.mkShell {
        name = "Swift Micro Interpreter";

        stdenv = pkgs.swift.stdenv;

        buildInputs = with pkgs; [
          gcc
          gnumake
          clang-tools
          flex
          bison

          swift
          sourcekit-lsp

          python314
        ];
      };
    };
}
