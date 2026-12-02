#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <math.h>

#include <unistd.h>

#include <GL/glew.h>
#include <GL/gl.h>
#include <GLFW/glfw3.h>
#include <soil2/SOIL2.h>

#define MAX(x, y) ((x) > (y) ? (x) : (y))

int main(void) {
        glfwInit();

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
        glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

        GLFWwindow* window = glfwCreateWindow(800, 600, "OpenGL", NULL, NULL);
        glfwMakeContextCurrent(window);

        glewExperimental = GL_TRUE;
        glewInit();

        GLuint vertex_buffer;
        glGenBuffers(1, &vertex_buffer);

        float vertices[] = {
                // pos        rgb             st
                -0.5,  0.5,   1.0, 0.0, 0.0,  0.0, 0.0,
                 0.5,  0.5,   0.0, 1.0, 0.0,  1.0, 0.0,
                 0.5, -0.5,   0.0, 0.0, 1.0,  1.0, 1.0,
                -0.5, -0.5,   1.0, 1.0, 1.0,  0.0, 1.0,
        };

        GLuint elements[] = {
                0, 1, 2,
                2, 3, 0,
        };

        GLuint vao;
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        GLuint ebo;
        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(elements), elements, GL_STATIC_DRAW);

        GLuint vbo;
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        const char *vertex_source =
                "#version 150 core\n"

                "uniform mat4 model;"
                "uniform mat4 view;"
                "uniform mat4 proj;"
                "uniform float t;"

                "in vec2 vert_pos;"
                "in vec3 vert_rgb;"
                "in vec2 vert_st;"

                "out vec2 frag_st;"
                "out vec3 frag_rgb;"

                "void main() {"
                        "frag_rgb = vert_rgb;"
                        "frag_st = vert_st;"
                        "gl_Position = proj*view*model * vec4(vert_pos, 0, 1);"
                "}";

        const char *fragment_source =
                "#version 150 core\n"

                "uniform sampler2D tex1;"
                "uniform sampler2D tex2;"

                "uniform float time;"

                "in vec3 frag_rgb;"
                "in vec2 frag_st;"

                "out vec4 out_rgb;"

                "void main() {"
                        "vec4 tex1_sample = texture(tex1, frag_st);"
                        "vec4 tex2_sample = texture(tex2, frag_st);"
                        "float factor = (sin(time * 3.0) + 1.0) / 2.0;"
                        "out_rgb = mix(tex1_sample, tex2_sample * vec4(frag_rgb, 1), factor);"
                "}";

        GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex_shader, 1, &vertex_source, NULL);
        glCompileShader(vertex_shader);

        GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment_shader, 1, &fragment_source, NULL);
        glCompileShader(fragment_shader);

        GLuint shader_program = glCreateProgram();
        glAttachShader(shader_program, vertex_shader);
        glAttachShader(shader_program, fragment_shader);
        glLinkProgram(shader_program);
        glUseProgram(shader_program);

        GLint pos_attrib = glGetAttribLocation(shader_program, "vert_pos");
        glEnableVertexAttribArray(pos_attrib);
        glVertexAttribPointer(pos_attrib, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), 0);

        GLint rgb_attrib = glGetAttribLocation(shader_program, "vert_rgb");
        glEnableVertexAttribArray(rgb_attrib);
        glVertexAttribPointer(rgb_attrib, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(2 * sizeof(float)));

        GLint st_attrib = glGetAttribLocation(shader_program, "vert_st");
        glEnableVertexAttribArray(st_attrib);
        glVertexAttribPointer(st_attrib, 2, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(5 * sizeof(float)));

        int w, h;
        uint8_t *texture_data;
        GLuint textures[2];

        glGenTextures(2, textures);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textures[0]);

        texture_data = SOIL_load_image("texture.png", &w, &h, 0, SOIL_LOAD_RGB);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, texture_data);
        SOIL_free_image_data(texture_data);
        glUniform1i(glGetUniformLocation(shader_program, "tex1"), 0);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, textures[1]);

        texture_data = SOIL_load_image("texture2.png", &w, &h, 0, SOIL_LOAD_RGB);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, texture_data);
        SOIL_free_image_data(texture_data);
        glUniform1i(glGetUniformLocation(shader_program, "tex2"), 1);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        GLint unif_time = glGetUniformLocation(shader_program, "time");
        float _time = 0;
        float angle = 3.1415926535;

        GLfloat model[16] = {
               -1,  0, 0, 0,
                0, -1, 0, 0,
                0,  0, 1, 0,
                0,  0, 0, 1,
        };

        GLfloat view[16] = {
                -0.707107, -0.408248,  0.577350, 0.000000,
                 0.707107, -0.408248,  0.577350, 0.000000,
                 0.000000,  0.816497,  0.577350, 0.000000,
                -0.000000, -0.000000, -2.078461, 1.000000,
        };

        GLfloat proj[16] = {
                1.810660, 0.000000, 0.000000, 0.000000,
                0.000000, 2.414213, 0.000000, 0.000000,
                0.000000, 0.000000, -1.222222, -1.000000,
                0.000000, 0.000000, -2.222222, 0.000000,
        };

        GLint unif_model = glGetUniformLocation(shader_program, "model");
        GLint unif_view = glGetUniformLocation(shader_program, "view");
        GLint unif_proj = glGetUniformLocation(shader_program, "proj");

        glUniformMatrix4fv(unif_view, 1, GL_FALSE, view);
        glUniformMatrix4fv(unif_proj, 1, GL_FALSE, proj);
        glUniformMatrix4fv(unif_model, 1, GL_FALSE, model);

        GLint unif_t = glGetUniformLocation(shader_program, "t");

        float cs, sn, t = 0;

        int frames_drawn = 0;
        time_t last_frame_time = time(NULL);
        time_t now;

        //glfwSwapInterval(0);

        while(!glfwWindowShouldClose(window)) {
                glfwSwapBuffers(window);
                glClearColor(0, 0, 0, 1);
                glClear(GL_COLOR_BUFFER_BIT);

                glfwPollEvents();

                glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
                ++frames_drawn;

                cs = cos(angle)*(sin(t) + 1.6);
                sn = sin(angle)*(sin(t) + 1.6);

                model[0] = cs;
                model[1] = -sn;
                model[4] = sn;
                model[5] = cs;

                _time += 0.01;
                angle += 0.01;
                t += 0.008;

                glUniform1f(unif_time, _time);
                glUniformMatrix4fv(unif_model, 1, GL_FALSE, model);
                glUniform1f(unif_t, t);

                now = time(NULL);
                if (difftime(now, last_frame_time) >= 1.) {
                        last_frame_time = now;
                        printf("frame time : %fms (%d fps)\r", 1000./frames_drawn, frames_drawn);
                        fflush(stdout);
                        frames_drawn = 0;
                }

                usleep(16000);
        }

        glfwTerminate();

        return 0;
}
