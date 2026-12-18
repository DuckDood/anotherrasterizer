#include <parser.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

parse_data load_obj(char *data) {
	parse_data info;
	int positions_max = 64; // arbitrary
	int positions_count = 0;
	vec3 *positions = malloc(positions_max * sizeof(vec3)); // wasted bytes :(

	int normals_max = 64; // arbitrary
	int normals_count = 0;
	vec3 *normals = malloc(normals_max * sizeof(vec3));

	int coords_max = 64; // arbitrary
	int coords_count = 0;
	vec2 *coords = malloc(coords_max * sizeof(vec2));

	int vertex_max = 64;
	int vertex_count = 0;
	info.positions = malloc(vertex_max * sizeof(vec3));
	info.normals = malloc(vertex_max * sizeof(vec3));
	info.texture_coordinates = malloc(vertex_max * sizeof(vec2));

	char *line = strtok(data, " \n");
	int line_nr = 1;
	int since_v = 10;
	while(line != NULL) {
		switch(line[0]) {
			case 'v':
				switch(line[1]) {
					case 't':
						coords[coords_count][0] = strtod(strtok(NULL, " \n"), NULL);
						coords[coords_count][1] = strtod(strtok(NULL, " \n"), NULL);
						coords_count++;
						if(coords_count >= coords_max) {
							coords_max *= 2;
							coords = realloc(coords, coords_max * sizeof(vec2));
						}
							break;
					case 'n':
						normals[normals_count][0] = strtod(strtok(NULL, " \n"), NULL);
						normals[normals_count][1] = strtod(strtok(NULL, " \n"), NULL);
						normals[normals_count][2] = strtod(strtok(NULL, " \n"), NULL);
						normals_count++;
						if(normals_count >= normals_max) {
							normals_max *= 2;
							normals = realloc(normals, normals_max * sizeof(vec3));
						}
						break;
					default:
						positions[positions_count][0] = strtod(strtok(NULL, " \n"), NULL);
						positions[positions_count][1] = strtod(strtok(NULL, " \n"), NULL);
						positions[positions_count][2] = strtod(strtok(NULL, " \n"), NULL);
						positions_count++;
						if(positions_count >= positions_max) {
							positions_max *= 2;
							positions = realloc(positions, positions_max * sizeof(vec3));
						}
				}
				break;
			case 'f':
				line = strtok(NULL, "\n");

				char char_temp[64];
				int char_top = 0;
				int index_type = 0;

				int indices[3];
				int inde = 0;

				int vert_count = 0;

				for(char *c = line; ; c++) {
					if(isdigit(*c)) {
						char_temp[char_top++] = *c;
					} else if(isdigit(*(c - 1))) {
						char_temp[char_top++] = '\0';
						char_top = 0;
						int index = strtol(char_temp, NULL, 10)-1;

						/*if(index_type == 0) {
						if(vert_count < 3) {
							info.positions[vertex_count++] = positions[index];
							if(vertex_count >= vertex_max) {
								vertex_max *= 2;
								info.positions = realloc(info.positions, vertex_max * sizeof(vec3));
							}
						} else {
							if(vertex_count+3 >= vertex_max) {
								vertex_max *= 2;
								info.positions = realloc(info.positions, vertex_max * sizeof(vec3));
							}
							int temp_v_count = vertex_count;
							info.positions[vertex_count++] = positions[index];
							info.positions[vertex_count++] = info.positions[temp_v_count-3];
							info.positions[vertex_count++] = info.positions[temp_v_count-1];
						}
						vert_count++;
						}*/
						indices[index_type] = index;
						
					}

					switch(*c) {
						case '\0':
						case ' ':
							index_type=0;
							if(vert_count < 3) {
								info.positions[vertex_count] = positions[indices[0]];
								info.texture_coordinates[vertex_count] = coords[indices[1]];
								info.normals[vertex_count] = normals[indices[2]];
								vertex_count++;
								if(vertex_count >= vertex_max) {
									vertex_max *= 2;
									info.positions = realloc(info.positions, vertex_max * sizeof(vec3));
									info.normals = realloc(info.normals, vertex_max * sizeof(vec3));
									info.texture_coordinates = realloc(info.texture_coordinates, vertex_max * sizeof(vec2));
								}
							} else {
								if(vertex_count+3 >= vertex_max) {
									vertex_max *= 2;
									info.positions = realloc(info.positions, vertex_max * sizeof(vec3));
									info.normals = realloc(info.normals, vertex_max * sizeof(vec3));
									info.texture_coordinates = realloc(info.texture_coordinates, vertex_max * sizeof(vec2));
								}
								int temp_v_count = vertex_count;
								info.positions[vertex_count + 0] = positions[indices[0]];
								info.positions[vertex_count + 1] = info.positions[temp_v_count-3];
								info.positions[vertex_count + 2] = info.positions[temp_v_count-1];

								info.texture_coordinates[vertex_count + 0] = coords[indices[1]];
								info.texture_coordinates[vertex_count + 1] = info.texture_coordinates[temp_v_count-3];
								info.texture_coordinates[vertex_count + 2] = info.texture_coordinates[temp_v_count-1];

								info.normals[vertex_count + 0] = normals[indices[2]];
								info.normals[vertex_count + 1] = info.normals[temp_v_count-3];
								info.normals[vertex_count + 2] = info.normals[temp_v_count-1];
								
								vertex_count += 3;
							}
							vert_count++;
							break;
						case '/':
							index_type++;
							break;
					}
					if(!*c) break;
				}
				break;
		}

		info.count = vertex_count;
		line = strtok(NULL, " \n");
		line_nr++;
	}
	return info;
}

parse_data load_obj_from_file(const char *filename) {
	FILE *obj_file = fopen(filename, "r");

	fseek(obj_file, 0, SEEK_END);
	int file_size = ftell(obj_file);
	fseek(obj_file, 0, SEEK_SET);

	char *buffer = malloc(file_size * sizeof(char));

	fread(buffer, 1, file_size, obj_file);

	parse_data data = load_obj(buffer);
	free(buffer);

	return data;
}
