{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  buildInputs = with pkgs; [
    gcc
    just
    glfw
    wayland
    vulkan-loader
    vulkan-headers
    glslang
    shaderc
    pkg-config
  ];

  shellHook = ''
  '';
}