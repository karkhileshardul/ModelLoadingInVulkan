Shaders taken from B-Corrected-Y\02-PerspectiveMatrix-Way

Traingle will be as defaulted with inverted Y, but will not be in ortho but perspective.
Recreation of Swapchain
C:\VulkanSDK\VulkanSDK\Bin\glslangValidator.exe -V -H -o Shader.vert.spv Shader.vert

-V -> Vulkan sathi
-H-> Human readable dump de
-o -> output file tayar kar.

ptexsaas
0x07230203->Magic number of SPIR-V

03022307

Format-Hex -path .\Shader.vert | Select-Object -First 1

           Path: C:\Users\karkhsha\Documents\temp\vulkan\02-BlueScreen\23-Shaders\Shader.vert

           00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F

00000000   23 76 65 72 73 69 6F 6E 20 34 35 30 20 63 6F 72  #version 450 cor

xxd -e Shader.vert.spv | head -n 1 (-e for endian ness)
