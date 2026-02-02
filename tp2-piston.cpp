/*
    tp2-piston.cpp
    Mécanisme de piston animé par une roue et deux bielles

    Auteurs: Walid KESBI et Abdelhakim NAHILI, 27 Janvier 2026
*/

#include <iostream>
#include <iomanip>
#include <cmath>
#include <vector>

// Pour générer glad.h : https://glad.dav1d.de/
//   C/C++, gl 4.5, OpenGL, Core, extensions: add all, local files
#include "glad.h"

// Pour définir des matrices : module vmath.h du OpenGL Red Book
//   https://github.com/openglredbook/examples/blob/master/include/vmath.h
// avec bugfix: erreur de signe dans Ortho().
// RQ: provoque un warning avec -O2, supprimé avec -fno-strict-aliasing
#include "vmath.h"

#include <GLFW/glfw3.h>


//------------------------------ T R I A N G L E S ----------------------------

class Triangles
{
    GLint m_vPos_loc, m_vCol_loc;

    GLfloat m_vertices[18] = {
       -0.7, -0.5, -0.1,
        0.8, -0.2, -0.1,
        0.1,  0.9,  0.3,
       -0.6,  0.7, -0.2,
        0.8,  0.8, -0.2,
        0.1, -0.9,  0.7
    };

    GLfloat m_colors[18] = {
        1.0, 0.6, 0.6,
        1.0, 0.6, 0.6,
        1.0, 0.6, 0.6,
        1.0, 0.0, 0.0,
        0.0, 1.0, 0.0,
        0.0, 0.0, 1.0
    };

public:
    Triangles (GLint vPos_loc, GLint vCol_loc)
        : m_vPos_loc {vPos_loc}, 
          m_vCol_loc {vCol_loc}
    {}


    void draw()
    {
        glVertexAttribPointer (m_vPos_loc, 3, GL_FLOAT, GL_FALSE, 0, m_vertices);
        glVertexAttribPointer (m_vCol_loc, 3, GL_FLOAT, GL_FALSE, 0, m_colors);

        glEnableVertexAttribArray (m_vPos_loc); 
        glEnableVertexAttribArray (m_vCol_loc);

        glDrawArrays (GL_TRIANGLES, 0, 6);

        glDisableVertexAttribArray (m_vPos_loc);
        glDisableVertexAttribArray (m_vCol_loc);
    }

}; // Triangles


//------------------------------ W I R E   C U B E ----------------------------

class WireCube
{
    int m_cube_color;
    GLfloat m_radius;
    GLint m_vPos_loc, m_vCol_loc;
    std::vector<GLfloat> m_vertices;
    std::vector<GLfloat> m_colors;

public:
    WireCube (int cube_color, GLfloat radius, GLint vPos_loc, GLint vCol_loc)
        : m_cube_color {cube_color},
          m_radius {radius},
          m_vPos_loc {vPos_loc}, 
          m_vCol_loc {vCol_loc}
    {
        int sa[] = {-1, -1,  1, 1}, sb[] = {-1,  1, -1, 1};
        GLfloat r = m_radius;

        auto vpush = [](std::vector<GLfloat>& v, GLfloat a, GLfloat b, GLfloat c) {
            v.push_back(a); v.push_back(b); v.push_back(c); 
        };

        for (int i = 0; i < 4; i++) {
            vpush (m_vertices, -r, r*sa[i], r*sb[i]);
            vpush (m_vertices,  r, r*sa[i], r*sb[i]);
        }
        for (int i = 0; i < 4; i++) {
            vpush (m_vertices, r*sa[i], -r, r*sb[i]);
            vpush (m_vertices, r*sa[i],  r, r*sb[i]);
        }
        for (int i = 0; i < 4; i++) {
            vpush (m_vertices, r*sa[i], r*sb[i], -r);
            vpush (m_vertices, r*sa[i], r*sb[i],  r);
        }

        if (m_cube_color == 1) {
            for (int i = 0; i < 24; i++) vpush (m_colors, 1.0, 1.0, 1.0);
        }
        else if (m_cube_color == 2) {
            for (int i = 0; i < 8; i++) vpush (m_colors, 1.0, 0.0, 0.0);
            for (int i = 0; i < 8; i++) vpush (m_colors, 0.0, 1.0, 0.0);
            for (int i = 0; i < 8; i++) vpush (m_colors, 0.0, 0.0, 1.0);
        }
    }


    void draw()
    {
        glVertexAttribPointer (m_vPos_loc, 3, GL_FLOAT, GL_FALSE, 0, 
            static_cast<void*>(m_vertices.data()) );
        glVertexAttribPointer (m_vCol_loc, 3, GL_FLOAT, GL_FALSE, 0, 
            static_cast<void*>(m_colors.data()) );

        glEnableVertexAttribArray (m_vPos_loc); 
        glEnableVertexAttribArray (m_vCol_loc);

        glDrawArrays (GL_LINES, 0, m_vertices.size()/3);

        glDisableVertexAttribArray (m_vPos_loc);
        glDisableVertexAttribArray (m_vCol_loc);
    }

}; // WireCube

//----------------------------------CYLINDER----------------------------------
class Cylinder
{
    GLfloat m_ep_cyl;
    GLfloat m_r_cyl;
    int   m_nb_fac;
    GLfloat m_coul_r, m_coul_v, m_coul_b;
    
    GLuint m_vao_face1;
    GLuint m_vao_face2;
    GLuint m_vao_side;

    GLuint m_vbo_face1[2];
    GLuint m_vbo_face2[2];
    GLuint m_vbo_side[2];

    int m_nb_face1;
    int m_nb_face2;
    int m_nb_side;

    GLint m_vPos_loc, m_vCol_loc;

public:
    Cylinder (GLfloat ep, GLfloat r, int nb, GLfloat cr, GLfloat cv, GLfloat cb, 
              GLint vPos_loc = 0, GLint vCol_loc = 1):
        m_ep_cyl {ep}, m_r_cyl {r}, m_nb_fac {nb},
        m_coul_r {cr}, m_coul_v {cv}, m_coul_b {cb},
        m_vPos_loc {vPos_loc}, m_vCol_loc {vCol_loc}
    {
        GLfloat z_top = +m_ep_cyl / 2.0f;
        GLfloat z_bot = -m_ep_cyl / 2.0f;
        GLfloat step = 2.0f * M_PI / m_nb_fac;

        //-----face avant-----
        std::vector<GLfloat> vertices_face1, colors_face1;
        vertices_face1.push_back(0.0f); vertices_face1.push_back(0.0f); vertices_face1.push_back(z_top);
        colors_face1.push_back(m_coul_r); colors_face1.push_back(m_coul_v); colors_face1.push_back(m_coul_b);

        for(int i=0; i<=m_nb_fac; i++){
            GLfloat angle = i*step;
            GLfloat x = m_r_cyl * cos(angle);
            GLfloat y = m_r_cyl * sin(angle);
            vertices_face1.push_back(x); vertices_face1.push_back(y); vertices_face1.push_back(z_top);
            colors_face1.push_back(m_coul_r); colors_face1.push_back(m_coul_v); colors_face1.push_back(m_coul_b);
        }
        m_nb_face1 = vertices_face1.size() / 3;
        
        glGenVertexArrays(1, &m_vao_face1);
        glBindVertexArray(m_vao_face1);

        glGenBuffers(2, m_vbo_face1);
        // Vertex buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo_face1[0]);
        glBufferData(GL_ARRAY_BUFFER, vertices_face1.size() * sizeof(GLfloat), vertices_face1.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(m_vPos_loc, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(m_vPos_loc);
        // Color buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo_face1[1]);
        glBufferData(GL_ARRAY_BUFFER, colors_face1.size() * sizeof(GLfloat), colors_face1.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(m_vCol_loc, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(m_vCol_loc);

        //-----face arrière-----
        std::vector<GLfloat> vertices_face2, colors_face2;
        vertices_face2.push_back(0.0f); vertices_face2.push_back(0.0f); vertices_face2.push_back(z_bot);
        colors_face2.push_back(m_coul_r); colors_face2.push_back(m_coul_v); colors_face2.push_back(m_coul_b);

        for(int i=0; i<=m_nb_fac; i++){
            GLfloat angle = i*step;
            GLfloat x = m_r_cyl * cos(angle);
            GLfloat y = m_r_cyl * sin(angle);
            vertices_face2.push_back(x); vertices_face2.push_back(y); vertices_face2.push_back(z_bot);
            colors_face2.push_back(m_coul_r); colors_face2.push_back(m_coul_v); colors_face2.push_back(m_coul_b);
        }
        m_nb_face2 = vertices_face2.size() / 3;

        glGenVertexArrays(1, &m_vao_face2);
        glBindVertexArray(m_vao_face2);
        glGenBuffers(2, m_vbo_face2);
        // Vertex buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo_face2[0]);
        glBufferData(GL_ARRAY_BUFFER, vertices_face2.size() * sizeof(GLfloat), vertices_face2.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(m_vPos_loc, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(m_vPos_loc);
        // Color buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo_face2[1]);
        glBufferData(GL_ARRAY_BUFFER, colors_face2.size() * sizeof(GLfloat), colors_face2.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(m_vCol_loc, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(m_vCol_loc);

        //-----côté-----
        std::vector<GLfloat> vertices_side, colors_side;
        cr = 0.8f * m_coul_r;
        cv = 0.8f * m_coul_v;
        cb = 0.8f * m_coul_b;

        for(int i=0; i<=m_nb_fac; i++){
            GLfloat angle = i*step;
            GLfloat x = m_r_cyl * cos(angle);
            GLfloat y = m_r_cyl * sin(angle);
            // point haut
            vertices_side.push_back(x); vertices_side.push_back(y); vertices_side.push_back(z_top);
            colors_side.push_back(cr); colors_side.push_back(cv); colors_side.push_back(cb);
            // point bas
            vertices_side.push_back(x); vertices_side.push_back(y); vertices_side.push_back(z_bot);
            colors_side.push_back(cr); colors_side.push_back(cv); colors_side.push_back(cb);
        }

        m_nb_side = vertices_side.size() / 3;

        glGenVertexArrays(1, &m_vao_side);
        glBindVertexArray(m_vao_side);
        glGenBuffers(2, m_vbo_side);
        // Vertex buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo_side[0]);
        glBufferData(GL_ARRAY_BUFFER, vertices_side.size() * sizeof(GLfloat), vertices_side.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(m_vPos_loc, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(m_vPos_loc);
        // Color buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo_side[1]);
        glBufferData(GL_ARRAY_BUFFER, colors_side.size() * sizeof(GLfloat), colors_side.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(m_vCol_loc, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
        glEnableVertexAttribArray(m_vCol_loc);

        glBindVertexArray(0);
    }
    void draw(bool flag_fill)
    {
        glPolygonMode(GL_FRONT_AND_BACK, flag_fill ? GL_FILL : GL_LINE);

        // face avant
        glBindVertexArray(m_vao_face1);
        glDrawArrays(GL_TRIANGLE_FAN, 0, m_nb_face1);
        // face arrière
        glBindVertexArray(m_vao_face2);
        glDrawArrays(GL_TRIANGLE_FAN, 0, m_nb_face2);
        // côté
        glBindVertexArray(m_vao_side);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, m_nb_side);

        glBindVertexArray(0);
    }

    ~Cylinder()
    {
        glDeleteVertexArrays(1, &m_vao_face1);
        glDeleteVertexArrays(1, &m_vao_face2);
        glDeleteVertexArrays(1, &m_vao_side);

        glDeleteBuffers(2, m_vbo_face1);
        glDeleteBuffers(2, m_vbo_face2);
        glDeleteBuffers(2, m_vbo_side);
    }
}; // Cylinder

//------------------------------------ A P P ----------------------------------

const double FRAMES_PER_SEC  = 30.0;
const double ANIM_DURATION   = 18.0;

// En salle TP mettre à 0 si l'affichage "bave"
const int NUM_SAMPLES = 16;

enum CamProj { P_ORTHO, P_FRUSTUM, P_MAX };


class MyApp
{
    bool m_ok = false;
    GLFWwindow* m_window = nullptr;
    double m_aspect_ratio = 1.0;
    bool m_anim_flag = false;
    int m_cube_color = 2;
    float m_radius = 0.5;
    float m_alpha = 0.0;
    float m_anim_angle = 0,  m_start_angle = 0;
    float m_cam_z, m_cam_r, m_cam_near, m_cam_far;
    bool m_depth_flag = true;
    CamProj m_cam_proj;

    bool m_fill_flag = true;

    const char* m_vertex_shader_text =
        "#version 330\n"
        "in vec4 vPos;\n"
        "in vec3 vCol;\n"
        "out vec3 color;\n"
        "uniform mat4 matMVP;\n"
        "\n"
        "void main()\n"
        "{\n"
        "    gl_Position = matMVP * vPos;\n"
        "    color = vCol;\n"
        "}\n";

    const char* m_fragment_shader_text =
        "#version 330\n"
        "in vec3 color;\n"
        "out vec4 fragColor;\n"
        "\n"
        "void main()\n"
        "{\n"
        "    fragColor = vec4(color, 1.0);\n"
        "}\n";

    GLuint m_program = 0;
    GLint m_vPos_loc, m_vCol_loc;
    GLint m_matMVP_loc;


    void animate()
    {
        auto frac_part = [](double x){ return x - std::floor(x); };

        // Change la coordonnée en fonction du temps
        double time = glfwGetTime();           // durée depuis init
        double slice = time / ANIM_DURATION;
        double a = frac_part(slice);
        m_anim_angle = m_start_angle + a*360.0;
    }


    void initGL()
    {
        std::cout << __func__ << std::endl;

        glEnable (GL_DEPTH_TEST);

        const GLuint vertex_shader = glCreateShader (GL_VERTEX_SHADER);
        glShaderSource (vertex_shader, 1, &m_vertex_shader_text, NULL);
        compile_shader (vertex_shader, "vertex");

        const GLuint fragment_shader = glCreateShader (GL_FRAGMENT_SHADER);
        glShaderSource (fragment_shader, 1, &m_fragment_shader_text, NULL);
        compile_shader (fragment_shader, "fragment");
     
        m_program = glCreateProgram();
        glAttachShader (m_program, vertex_shader);
        glAttachShader (m_program, fragment_shader);
        link_program (m_program);

        // Récupère l'identifiant des "variables" dans les shaders
        m_vPos_loc = glGetAttribLocation (m_program, "vPos");
        m_vCol_loc = glGetAttribLocation (m_program, "vCol");
        m_matMVP_loc = glGetUniformLocation (m_program, "matMVP");

    }
    


    void displayGL()
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(m_program);

        // Matrice de projection
        vmath::mat4 P;
        set_projection(P);

        // Paramètre d’animation
        float alphaDeg = m_alpha;
        float alphaRad = m_alpha * M_PI / 180.0f;

        // Paramètres mécaniques (choisis librement)
        float xG = 1.2f;   // centre roue
        float yG = 0.0f;

        
        float GH = 0.4f;   // longueur bielle 1
        float HJ = 0.5f;   // longueur bielle 2
        
        // Calcul du point H (rotation autour de G)
        float xH = xG + GH * cos(alphaRad);
        float yH = yG + GH * sin(alphaRad);
        
        // Calcul du point J (glissière horizontale)
        float temp = HJ * HJ - yH * yH;
        if (temp < 0.0f) temp = 0.0f;
        
        float xJ = xH - sqrt(temp);
        float yJ = 0.0f;


        float xK = -0.1f;   // support fixe piston
        float yK = 0.0f;

        // Angle beta de la bielle HJ
        float beta = atan2(yH - yJ, xH - xJ);
        float betaDeg = beta * 180.0f / M_PI;

 
        // Création des cylindres
        Cylinder roue     (0.2f, 0.5f, 30, 0.0f, 0.7f, 1.0f, m_vPos_loc, m_vCol_loc);
        Cylinder axe      (0.4f, 0.05f, 20, 0.2f, 0.2f, 0.9f, m_vPos_loc, m_vCol_loc);
        Cylinder axeH      (0.4f, 0.05f, 20, 0.2f, 0.9f, 0.2f, m_vPos_loc, m_vCol_loc);
        Cylinder roueH  (0.1f,  0.1f, 20, 0.3f, 0.9f, 0.2f, m_vPos_loc, m_vCol_loc);
        Cylinder bielleHJ  (HJ,  0.06f, 20, 0.2f, 0.9f, 0.2f, m_vPos_loc, m_vCol_loc);
        Cylinder axeJ      (0.3f, 0.05f, 20, 0.2f, 0.9f, 0.2f, m_vPos_loc, m_vCol_loc);
        Cylinder roueJ1  (0.1f,  0.1f, 20, 0.3f, 0.9f, 0.2f, m_vPos_loc, m_vCol_loc);
        Cylinder roueJ2  (0.1f,  0.1f, 20, 0.3f, 0.2f, 0.9f, m_vPos_loc, m_vCol_loc);
        Cylinder bielleJK  (0.6f, 0.05f, 20, 0.3f, 0.2f, 0.9f, m_vPos_loc, m_vCol_loc);
        Cylinder piston   (0.5f, 0.2f, 30, 0.7f, 0.7f, 0.0f, m_vPos_loc, m_vCol_loc);

        vmath::mat4 M, MVP;

        // Roue (centrée en G, rotation alpha)
        M = vmath::translate(xG, yG, 0.0f)
        * vmath::rotate(alphaDeg, 0.0f, 0.0f, 1.0f);

        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        roue.draw(m_fill_flag);

        // Axe de la roue (fixe)
        M = vmath::translate(xG, yG, -0.08f);
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        axe.draw(m_fill_flag);

        // Axe de H fixe
        M = vmath::translate(xH, yH, 0.1f) * vmath::rotate(alphaDeg, 0.0f, 0.0f, 1.0f);
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        axeH.draw(m_fill_flag);

        // roue H
        M = vmath::translate(xH, yH, 0.2f)
        * vmath::rotate(alphaDeg, 0.0f, 0.0f, 1.0f);

        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        roueH.draw(m_fill_flag);

        // Bielle HJ
        M = vmath::translate(xJ, yJ, 0.24f)
            * vmath::rotate(betaDeg, 0.0f, 0.0f, 1.0f)
            * vmath::translate(HJ / 2.0f, 0.0f, 0.0f)
            * vmath::rotate(90.0f, 0.0f, 1.0f, 0.0f);    

        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        bielleHJ.draw(m_fill_flag);

        // Axe en J
        M = vmath::translate(xJ, yJ, 0.3f) * vmath::rotate(betaDeg, 0.0f, 0.0f, 1.0f);
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        axeJ.draw(m_fill_flag);

        // Roue1 en J
        M = vmath::translate(xJ, yJ, 0.2f)
        * vmath::rotate(betaDeg, 0.0f, 0.0f, 1.0f);
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        roueJ1.draw(m_fill_flag);

        // Roue2 en J
        M = vmath::translate(xJ, yJ, 0.4f)
        * vmath::rotate(betaDeg, 0.0f, 0.0f, 1.0f);
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        roueJ2.draw(m_fill_flag);

        float xJK = (xJ + xK)-0.2f;
        float yJK = yK; // always horizontal
        
        // Bielle JK (translation uniquement)
        M = vmath::translate(xJK, yJK, 0.4f)
        * vmath::rotate(90.0f, 0.0f, 1.0f, 0.0f);
        
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        bielleJK.draw(m_fill_flag);

        float xPiston = xJK - 0.5f;

        // Piston (translation uniquement)
        M = vmath::translate(xPiston, yJK, 0.4f) * vmath::rotate(90.0f, 0.0f, 1.0f, 0.0f);
        MVP = P * M;
        glUniformMatrix4fv(m_matMVP_loc, 1, GL_FALSE, MVP);
        piston.draw(m_fill_flag);
    }


    void set_projection (vmath::mat4& matrix)
    {
        matrix = vmath::mat4::identity();

        GLfloat hr = m_cam_r, wr = hr * m_aspect_ratio;
        switch (m_cam_proj) {
        case P_ORTHO :
            matrix = matrix * vmath::ortho (-wr, wr, -hr, hr, m_cam_near, m_cam_far);
            break;
        case P_FRUSTUM :
            matrix = matrix * vmath::frustum (-wr, wr, -hr, hr, m_cam_near, m_cam_far);
            break;
        default: ;
        }

        vmath::vec3 eye {0, 0, (float)m_cam_z}, center {0, 0, 0}, up {0, 1., 0};
        matrix = matrix * vmath::lookat (eye, center, up);

        // Rotation de la scène pour l'animation, tout en float pour le template
        matrix = matrix * vmath::rotate (m_anim_angle, 0.f, 1.f, 0.15f);
    }


    void compile_shader (GLuint shader, const char* name)
    {
        std::cout << "Compile " << name << " shader...\n";
        glCompileShader (shader);

        GLint isCompiled = 0;
        glGetShaderiv (shader, GL_COMPILE_STATUS, &isCompiled);
        if (isCompiled == GL_FALSE) m_ok = false;

        GLsizei maxLength = 2048, length;
        char infoLog[maxLength];
        glGetShaderInfoLog (shader, maxLength, &length, infoLog);

        if (length == 0) return;
        if (isCompiled == GL_TRUE)
             std::cout << "Compilation messages:\n";
        else std::cout << "### Compilation errors:\n";
        std::cout << infoLog << std::endl;
    }


    void link_program (GLuint program)
    {
        std::cout << "Link program...\n";
        glLinkProgram (program);
    
        GLint status;
        glGetProgramiv (program, GL_LINK_STATUS, &status);
        if (status == GL_FALSE) m_ok = false;

        GLsizei maxLength = 2048, length;
        char infoLog[maxLength];
        glGetProgramInfoLog (program, maxLength, &length, infoLog);

        if (length == 0) return;
        if (status == GL_TRUE)
             std::cout << "Linking messages:\n";
        else std::cout << "### Linking errors:\n";
        std::cout << infoLog << std::endl;
    }


    void cam_init()
    {
        m_cam_z = 3; m_cam_r = 0.5; m_cam_near = 1; m_cam_far = 5; 
        m_cam_proj = P_FRUSTUM;
    }


    void set_viewport (int width, int height)
    {
        glViewport (0, 0, width, height);
        m_aspect_ratio = (double) width / height;
    }


    static void on_reshape_func (GLFWwindow* window, int width, int height)
    {
        std::cout << __func__ << " "
            << width << " " << height << std::endl;

        MyApp* that = static_cast<MyApp*>(glfwGetWindowUserPointer (window));
        that->set_viewport (width, height);
    }


    static void print_help()
    {
        std::cout << "h help  i init  a anim  p proj  zZ cam_z  rR radius  "
                  << "nN near  fF far  dD dist  b z-buffer  c cube" << std::endl;
    }


    void print_projection()
    {
        switch (m_cam_proj) {
        case P_ORTHO   : std::cout << "Ortho:   ";   break;
        case P_FRUSTUM : std::cout << "Frustum: "; break;
        default: ;
        }
        GLfloat hr = m_cam_r, wr = hr * m_aspect_ratio;
        std::cout << std::fixed << std::setprecision(1) 
                  << -wr  << ", " <<  wr  << ", " 
                  << -hr  << ", " <<  hr  << ", " 
                  << m_cam_near  << ", " <<  m_cam_far << " ; " 
                  << "cam_z = " << m_cam_z << std::endl;
    }


    static void on_key_func (GLFWwindow* window, int key, int scancode, 
        int action, int mods)
    {
        //std::cout << __func__ << " " << key << " " << scancode << " " 
        //    << action << " " << mods << std::endl;

        // action = GLFW_PRESS ou GLFW_REPEAT ou GLFW_RELEASE
        if (action == GLFW_RELEASE) return;

        MyApp* that = static_cast<MyApp*>(glfwGetWindowUserPointer (window));

        int trans_key = translate_qwerty_to_azerty (key, scancode);
        switch (trans_key) {

        case GLFW_KEY_I :
            that->cam_init ();
            break;
        case GLFW_KEY_A :
            that->m_anim_flag = !that->m_anim_flag;
            if (that->m_anim_flag) {
                that->m_start_angle = that->m_anim_angle;
                glfwSetTime (0);
            }
            break;
        case GLFW_KEY_P : {
            int k = static_cast<int>(that->m_cam_proj) + 1;
            if (k >= static_cast<int>(P_MAX)) k = 0;
            that->m_cam_proj = static_cast<CamProj>(k);
            // Heuristique pour garder sensiblement la même taille
            if (that->m_cam_proj == P_FRUSTUM) that->m_cam_r /= 2.5;
            else if (that->m_cam_proj == P_ORTHO) that->m_cam_r *= 2.5;
            break;
        }
        case GLFW_KEY_SPACE:
            // Incrémente m_alpha => animation manuelle
            that->m_alpha += 5.0f;
            break;    
        case GLFW_KEY_Z :
            change_val_mods (that->m_cam_z, mods, 0.1, -100);
            break;
        case GLFW_KEY_R :
            change_val_mods (that->m_cam_r, mods, 0.1, 0.1);
            break;
        case GLFW_KEY_N :
            change_val_mods (that->m_cam_near, mods, 0.1, 0.1);
            break;
        case GLFW_KEY_F :
            change_val_mods (that->m_cam_far, mods, 0.1, 0.1);
            break;
        case GLFW_KEY_D :
            change_val_mods (that->m_cam_z, mods, 0.1, -100);
            change_val_mods (that->m_cam_near, mods, 0.1, 0.1);
            change_val_mods (that->m_cam_far, mods, 0.1, 0.1);
            break;
        case GLFW_KEY_B :
            that->m_depth_flag = !that->m_depth_flag;
            std::cout << "depth_flag is " << that->m_depth_flag << std::endl;
            if (that->m_depth_flag) glEnable(GL_DEPTH_TEST);
            else glDisable(GL_DEPTH_TEST);
            break;
        case GLFW_KEY_C :
            that->m_cube_color = (that->m_cube_color+1) % 3;
            break;
        case GLFW_KEY_L :
            that->m_fill_flag = !that->m_fill_flag;
            std::cout << "fill_flag is " << that->m_fill_flag << std::endl;
            break;
        case GLFW_KEY_H :
            print_help ();
            break;
        case GLFW_KEY_ESCAPE :
            that->m_ok = false;
            break;
        default: 
            return;
        }

        that->print_projection();
    }


    template <typename T>
    static void change_val_mods (T& val, int mods, double incr, double min_val)
    {
        val += (mods & GLFW_MOD_SHIFT) ? incr : -incr;
        if (val <= min_val) val = min_val;
    }


    static int translate_qwerty_to_azerty (int key, int scancode)
    {
        // https://www.glfw.org/docs/latest/group__keys.html
        // QWERTY -> AZERTY
        switch (key) {
            case GLFW_KEY_Q : return GLFW_KEY_A;
            case GLFW_KEY_A : return GLFW_KEY_Q;
            case GLFW_KEY_W : return GLFW_KEY_Z;
            case GLFW_KEY_Z : return GLFW_KEY_W;
            case GLFW_KEY_SEMICOLON : return GLFW_KEY_M;
        }

        // Détection des différences non corrigées
        const char* name = glfwGetKeyName (key, scancode);
        if (name != NULL) { 
            int capital = toupper(name[0]);
            if (capital != key) {
                std::cout << __func__ << " DIFF " 
                    << capital << " " << key << std::endl;
            }
        }
        return key;
    }


    static void on_error_func (int error, const char* description)
    {
        std::cerr << "Error: " << description << std::endl;
    }

public:

    MyApp()
    {
        if (!glfwInit()) {
            std::cerr << "GLFW: initialization failed" << std::endl;
            return;
        }
        glfwSetErrorCallback (on_error_func);

        // Hints à spécifier avant la création de la fenêtre
        //   https://www.glfw.org/docs/latest/window.html#window_hints_fb

        if (NUM_SAMPLES > 0)
            glfwWindowHint (GLFW_SAMPLES, NUM_SAMPLES);

        // On demande une version spécifique d'OpenGL
        glfwWindowHint (GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint (GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint (GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

        // Création de la fenêtre
        m_window = glfwCreateWindow (640, 480, "Shaders et projection", NULL, NULL);
        if (!m_window) {
            std::cerr << "GLFW: window creation failed" << std::endl;
            return;
        }

        // Les callbacks pour GLFW étant statiques, on mémorise l'instance
        glfwSetWindowUserPointer (m_window, this);
        glfwSetWindowSizeCallback (m_window, on_reshape_func);
        glfwSetKeyCallback (m_window, on_key_func);

        // Rend le contexte GL courant. Tous les appels GL seront placés après.
        glfwMakeContextCurrent (m_window);
        glfwSwapInterval (1);
        m_ok = true;

        cam_init();
        print_help();

        // Initialisation de la machinerie GL en utilisant GLAD.
        gladLoadGL(); 
        std::cout << "Loaded OpenGL "
            << GLVersion.major << "." << GLVersion.minor << std::endl;

        // Mise à jour viewport et ratio avec taille réelle de la fenêtre
        int width, height;
        glfwGetWindowSize (m_window, &width, &height);
        set_viewport (width, height);

        initGL();
    }


    void run()
    {
        while (m_ok && !glfwWindowShouldClose (m_window))
        {
            displayGL();
            glfwSwapBuffers (m_window);

            if (m_anim_flag) {
                glfwWaitEventsTimeout (1.0/FRAMES_PER_SEC);
                animate();
            }
            else glfwWaitEvents();
        }
    }

    ~MyApp()
    {
        if (m_window) glfwDestroyWindow (m_window);
        glfwTerminate();
    }

}; // MyApp


int main() 
{
    MyApp app;
    app.run();
}
