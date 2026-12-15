add_mandrill_executable(NBodySim)

target_sources(NBodySim PRIVATE
		"NBodySim.cpp"
		"LineRenderer.cpp"
		"LineRenderer.h"
		"PointRenderer.cpp"
		"PointRenderer.h"
		"RayMarchRenderer.cpp"
		"RayMarchRenderer.h"
		"FroxelRenderer.cpp"
		"FroxelRenderer.h"
		"Particle.h"
		"ParticleSystem.cpp"
		"ParticleSystem.h"
)

add_shaders(NBodySim
		"shaders/Lines.vert"
    	"shaders/Lines.frag"
		"shaders/Points.vert"
		"shaders/Points.frag"
		"shaders/Fullscreen.vert"
		"shaders/RayMarcher.frag"
		"shaders/ComputeShader.comp"
		"shaders/Froxel.frag"
)
