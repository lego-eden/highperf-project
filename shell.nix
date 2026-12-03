{
  pkgs ? import (
    fetchTarball "https://github.com/NixOS/nixpkgs/archive/d9479961b0aad699cf4ab2f6b5b4d8751dabeaea.tar.gz"
  ) {}
}:
let
  shadercLib = pkgs.lib.getLib pkgs.shaderc;
  shaderc-combined = pkgs.runCommand "shaderc-combined" {} ''
    mkdir -p $out/lib
    ln -s ${shadercLib}/lib/libshaderc_shared.so* $out/lib/
    ln -s ${shadercLib}/lib/libshaderc_shared.so $out/lib/libshaderc_combined.so
  '';
  runtimeLibs = with pkgs; [
    vulkan-loader
    shaderc
    libGL
    wayland
    libxkbcommon
    libx11
    libxrandr
    libxinerama
    libxcursor
    libxi
  ];
in
pkgs.mkShell {
  nativeBuildInputs = with pkgs; [
    gnumake
    cmake
    ninja
    pkg-config
  ];
  buildInputs = with pkgs; [
    glm
    vulkan-volk
    sdl3
    vulkan-memory-allocator
    vulkan-tools
    vulkan-headers
    vulkan-helper
    vulkan-caps-viewer
    vulkan-tools-lunarg
    vulkan-validation-layers
    vulkan-utility-libraries
    glslang
    shader-slang
    shaderc-combined
    tinyobjloader
    ktx-tools
    spirv-tools
    spirv-cross
    spirv-headers
    clang-tools
    wayland-scanner
    openvdb
    libffi
  ] ++ runtimeLibs;
  shellHook = ''
    export VULKAN_SDK="${pkgs.vulkan-headers}"
    export VK_LAYER_PATH="${pkgs.vulkan-validation-layers}/share/vulkan/explicit_layer.d:$VK_LAYER_PATH"
    export LD_LIBRARY_PATH="${pkgs.lib.makeLibraryPath runtimeLibs}:/run/opengl-driver/lib:/run/opengl-driver-32/lib:$LD_LIBRARY_PATH"
  '';
}
