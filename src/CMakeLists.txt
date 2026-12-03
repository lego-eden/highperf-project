add_mandrill_executable(Example)

target_sources(Example PRIVATE
	"Example.cpp"
)

add_shaders(Example
	"VertexShader.vert"
	"FragmentShader.frag"
)
