varying vec3 v_world_position;
varying vec4 v_color;

uniform vec4 u_color;

void main()
{
	//vertex alpha fades the cone towards its far edge
	gl_FragColor = vec4(u_color.rgb, u_color.a * v_color.a);
}
