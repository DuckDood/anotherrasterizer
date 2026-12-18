#include <parser.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

parse_data load_obj(char *data) {
	parse_data info;
	int positions_max = 64; // arbitrary
	int positions_count = 0;
	vec3 *positions = malloc(positions_max * sizeof(vec3)); // wasted bytes :(

	int vertex_max = 64;
	int vertex_count = 0;
	info.positions = malloc(vertex_max * sizeof(vec3));

	char *line = strtok(data, " \n");
	int line_nr = 1;
	int since_v = 10;
	while(line != NULL) {
		if(!strcmp(line, "v")) {
			positions[positions_count][0] = strtod(strtok(NULL, " \n"), NULL);
			positions[positions_count][1] = strtod(strtok(NULL, " \n"), NULL);
			positions[positions_count][2] = strtod(strtok(NULL, " \n"), NULL);
			positions_count++;
			if(positions_count >= positions_max) {
				positions_max *= 2;
				positions = realloc(positions, positions_max * sizeof(vec3));
			}
		} else if(!strcmp(line, "f")) {
			line = strtok(NULL, "\n");
			int index = 0;
			int pos = 0; 
			int count = 0;
			while(1) {
				int positions_index = strtol(line + index, NULL, 10) - 1;
				if(count < 3) {
					info.positions[vertex_count++] = positions[positions_index];
					if(vertex_count >= vertex_max) {
						vertex_max *= 2;
						info.positions = realloc(info.positions, vertex_max * sizeof(vec3));
					}
				} else {
					if(vertex_count+4 >= vertex_max) {
						vertex_max *= 2;
						info.positions = realloc(info.positions, vertex_max * sizeof(vec3));
					}
					int temp_v_count = vertex_count;
					info.positions[vertex_count++] = positions[positions_index];
					info.positions[vertex_count++] = info.positions[temp_v_count-3];
					info.positions[vertex_count++] = info.positions[temp_v_count-1];

				}
				pos = strcspn(line + index, " ");
				if(pos == strlen(line + index)) {
					break;
				}
				index += pos + 1;
				count++;
			}
		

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
