add_mandrill_executable(NBodySim)

target_sources(NBodySim PRIVATE
  "NBodySim.cpp"
)

add_shaders(NBodySim
	"VertexShader.vert"
	"FragmentShader.frag"
  "ComputeShader.comp"
)
