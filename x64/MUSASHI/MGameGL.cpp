/* x64 versions of the functions of Jet2's MUSASHI/MGameGL.cpp written in x86 assembly (see x64/MUSASHI/MMath.cpp). */

// Address: 0x0014DA30
// The diagonal products of two 4x4 matrices in shader constant layout: row r of b times the scale of a, the
// last row plus a's translation, written as columns. Returns the output.
float * __fastcall MultiplyForShader(float * a, float * b) {
	float * out = g_shaderProduct;
	for (int r = 0; r < 4; r++) {
		const float * row = b + r * 4;
		float x = row[0] * a[0];
		float y = row[1] * a[5];
		float z = row[2] * a[10];
		float w = row[2] * a[11];
		if (r == 3) {
			x += a[12];
			y += a[13];
			z += a[14];
		}
		out[r] = x;
		out[4 + r] = y;
		out[8 + r] = z;
		out[12 + r] = w;
	}
	return out;
}
