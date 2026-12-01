varying vec3 v_world_position;
varying vec3 v_normal;
varying vec2 v_uv;

uniform vec4 u_color;
uniform sampler2D u_texture;
uniform vec3 u_camera_pos;
uniform vec3 u_light_dir;     //direction towards the moon
uniform vec3 u_ambient;
uniform vec3 u_fog_color;
uniform float u_fog_distance;
uniform float u_emissive;     //0 lit, 1 full bright
uniform vec3 u_lamp_pos;      //warm light carried by the player
uniform float u_lamp_radius;

void main()
{
	vec4 albedo = u_color * texture2D(u_texture, v_uv);
	vec3 N = normalize(v_normal);

	float moon = max(dot(N, normalize(u_light_dir)), 0.0);
	vec3 to_lamp = u_lamp_pos - v_world_position;
	float lamp_att = clamp(1.0 - length(to_lamp) / u_lamp_radius, 0.0, 1.0);
	float lamp = max(dot(N, normalize(to_lamp)), 0.0) * lamp_att * lamp_att;

	vec3 light = u_ambient + vec3(0.55, 0.62, 0.85) * moon * 0.6 + vec3(1.0, 0.8, 0.55) * lamp;
	vec3 color = mix(albedo.rgb * light, albedo.rgb, u_emissive);

	float fog = clamp(length(u_camera_pos - v_world_position) / u_fog_distance, 0.0, 1.0);
	gl_FragColor = vec4(mix(color, u_fog_color, fog * fog), albedo.a);
}
