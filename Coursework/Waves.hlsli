//https://catlikecoding.com/unity/tutorials/flow/waves/
static const float PI = 3.14159265f;

struct Wave
{
	float steep;
	float wavelength;
	float2 direction;
};

float3 CalcWave(float3 vPosition, Wave wave, float time, inout float3 binormal, inout float3 tangent)
{
	// k is the wavenumber (spatial frequency of a wave in radians per unit distance)
	float k = 2 * PI / wave.wavelength;
	
	// c is the phase speed, calculated using the wavenumber and the pull of gravity
	// (in this case 9.8, the value of gravity on Earth, is used)
	float c = sqrt(9.8 / k);
	
	// d is the wave direction
	float2 d = normalize(wave.direction);
	
	// f is the wave function. We can access horizontal components by using sin(f),
	// and the vertical (Y) component with cos(f).
	float f = k * (dot(d, vPosition.xz) - c * time);
	
	// a is the amplitude modelled using the wave steepness and wavenumber.
	// This gives it a relationship with the wavelength and frequency - the more frequent a wave is the less tall it can be.
	float a = wave.steep / k;
	
	// Modify the tangent and binormal.
	tangent += float3(
		-d.x * d.x * (wave.steep * sin(f)),
		d.x * (wave.steep * cos(f)),
		-d.x * d.y * (wave.steep * sin(f))
	);
	binormal += float3(
		-d.x * d.y * (wave.steep * sin(f)),
		d.y * (wave.steep * cos(f)),
		-d.y * d.y * (wave.steep * sin(f))
	);
	
	// Return how much to displace this vertex from its original position.
	return float3(
		d.x * (a * cos(f)),
		a * sin(f),
		d.y * (a * cos(f))
	);
}