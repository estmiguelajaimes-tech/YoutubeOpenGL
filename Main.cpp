// LIBRERIAS


// GLAD permite usar funciones modernas de OpenGL
#include <glad/glad.h>|

// GLFW se usa para crear la ventana y manejar mouse/teclado
#include <GLFW/glfw3.h>

#include <iostream>
#include <vector>
#include <cmath>

// TAMAÑO DE LA VENTANA

const int WIDTH = 1000;
const int HEIGHT = 700;

// SHADERS

// Vertex Shader
// Se ejecuta por cada vertice/punto
const char* vertexShaderSource = R"(
#version 330 core

layout (location = 0) in vec2 aPos;

void main()
{
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";
// Fragment Shader
// Se encarga del color de los pixeles
const char* fragmentShaderSource = R"(
#version 330 core

out vec4 FragColor;

uniform vec3 uColor;

void main()
{
    FragColor = vec4(uColor, 1.0);
}
)";

// VARIABLES 
// Vector donde se guardan todos los puntos
std::vector<float> vertices;
// Objetos de OpenGL
GLuint VAO, VBO;
// Programa shader
GLuint shaderProgram;

// Variable para controlar los 2 clicks de la linea
bool esperandoSegundoPunto = false;
// Punto inicial de la linea
int xInicio = 0;
int yInicio = 0;
// Modos de dibujo
bool modoLinea = true;
bool modoCirculo = false;
// Activar o desactivar relleno
bool rellenarCirculo = false;
// Color actual del dibujo
float colorR = 1.0f;
float colorG = 1.0f;
float colorB = 1.0f;
// Radio inicial del circulo
int radioCirculo = 50;

// BOTONES 
// Esta estructura representa un boton
struct Boton
{
    // Posicion y tamaño
    int x;
    int y;
    int w;
    int h;
    // Tipo de boton
    int tipo;
    // Color visual del boton
    float r;
    float g;
    float b;
};
// Vector donde se almacenan los botones
std::vector<Boton> botones;

// CONVERSIONES

// OpenGL usa coordenadas entre -1 y 1
// Esta funcion convierte X de pixeles a OpenGL
float convertirX(int x)
{
    return (2.0f * x) / WIDTH - 1.0f;
}
// Convierte Y de pixeles a OpenGL
float convertirY(int y)
{
    return 1.0f - (2.0f * y) / HEIGHT;
}

// AGREGAR PUNTO

void agregarPunto(int x, int y)
{
    vertices.push_back(convertirX(x));
    vertices.push_back(convertirY(y));
}

// BUFFER

void actualizarBuffer()
{
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_DYNAMIC_DRAW
    );
}

// LINEA BRESENHAM

void lineaBresenham(int x0, int y0, int x1, int y1)
{
    // Diferencias entre puntos
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    // Direccion del movimiento
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    // Error acumulado
    int err = dx - dy;

    while (true)
    {
        // Dibujar punto
        agregarPunto(x0, y0);
        // Si llegamos al final, terminamos
        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;
        // Movimiento en X
        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }
        // Movimiento en Y
        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

// CIRCULO
// Dibuja una linea horizontal
// Se usa para rellenar el circulo
void lineaHorizontal(int x1, int x2, int y)
{
    for (int x = x1; x <= x2; x++)
    {
        agregarPunto(x, y);
    }
}
// Dibuja los 8 octantes del circulo
void dibujarOctantes(int xc, int yc, int x, int y)
{
    // Si el circulo debe rellenarse
    if (rellenarCirculo)
    {
        lineaHorizontal(xc - x, xc + x, yc + y);
        lineaHorizontal(xc - x, xc + x, yc - y);

        lineaHorizontal(xc - y, xc + y, yc + x);
        lineaHorizontal(xc - y, xc + y, yc - x);
    }
    else
    {
        // Solo contorno
        agregarPunto(xc + x, yc + y);
        agregarPunto(xc - x, yc + y);

        agregarPunto(xc + x, yc - y);
        agregarPunto(xc - x, yc - y);

        agregarPunto(xc + y, yc + x);
        agregarPunto(xc - y, yc + x);

        agregarPunto(xc + y, yc - x);
        agregarPunto(xc - y, yc - x);
    }
}
// ALGORITMO DE BRESENHAM PARA CIRCULOS
void circuloBresenham(int xc, int yc, int r)
{
    // Coordenadas iniciales
    int x = 0;
    int y = r;
    // Variable de decision
    int d = 3 - 2 * r;

    while (y >= x)
    {
        // Dibujar octantes
        dibujarOctantes(xc, yc, x, y);

        x++;
        // Actualizar decision
        if (d > 0)
        {
            y--;

            d = d + 4 * (x - y) + 10;
        }
        else
        {
            d = d + 4 * x + 6;
        }
    }
}

// BOTONES

void crearBotones()
{
    // modos
    botones.push_back({20,20,120,40,0,1,0,0}); // linea
    botones.push_back({20,80,120,40,1,0,1,0}); // circulo
    botones.push_back({20,140,120,40,2,0,0,1}); // relleno

    // colores
    botones.push_back({20,230,40,40,3,1,0,0}); // rojo
    botones.push_back({70,230,40,40,4,0,1,0}); // verde
    botones.push_back({120,230,40,40,5,0,0,1}); // azul

    // borrar
    botones.push_back({20,320,120,40,6,1,1,1});

    // tamaño
    botones.push_back({20,400,50,40,7,1,1,0}); // +
    botones.push_back({90,400,50,40,8,1,0,1}); // -
}

bool clickBoton(double mx, double my, Boton b)
{
    return (
        mx >= b.x &&
        mx <= b.x + b.w &&
        my >= b.y &&
        my <= b.y + b.h
    );
}
// PROCESAR BOTONES
void procesarBoton(int tipo)
{
    switch(tipo)
    {
        // Modo linea
        case 0:
            modoLinea = true;
            modoCirculo = false;
            std::cout << "Modo linea\n";
            break;
            // Modo circulo
        case 1:
            modoLinea = false;
            modoCirculo = true;
            std::cout << "Modo circulo\n";
            break;
            // Activar relleno
        case 2:
            rellenarCirculo = !rellenarCirculo;
            std::cout << "Relleno: " << rellenarCirculo << "\n";
            break;
            // Color rojo
        case 3:
            colorR = 1;
            colorG = 0;
            colorB = 0;
            break;
            // Color verde
        case 4:
            colorR = 0;
            colorG = 1;
            colorB = 0;
            break;
            // Color azul
        case 5:
            colorR = 0;
            colorG = 0;
            colorB = 1;
            break;
            // Borrar pantalla
        case 6:
            vertices.clear();
            actualizarBuffer();
            std::cout << "Pantalla borrada\n";
            break;
            // Aumentar tamaño
        case 7:
            radioCirculo += 5;
            std::cout << "Radio: " << radioCirculo << "\n";
            break;
            // Disminuir tamaño
        case 8:
            if(radioCirculo > 5)
                radioCirculo -= 5;

            std::cout << "Radio: " << radioCirculo << "\n";
            break;
    }
}

// RECTANGULO
// Esta funcion dibuja los botones
void dibujarRectangulo(
    int x,
    int y,
    int w,
    int h,
    float r,
    float g,
    float b)
{
    // Coordenadas del rectangulo
    float rect[] =
    {
        convertirX(x), convertirY(y),
        convertirX(x+w), convertirY(y),
        convertirX(x+w), convertirY(y+h),

        convertirX(x), convertirY(y),
        convertirX(x+w), convertirY(y+h),
        convertirX(x), convertirY(y+h)
    };

    GLuint tempVAO, tempVBO;
    // Crear buffers temporales
    glGenVertexArrays(1, &tempVAO);
    glGenBuffers(1, &tempVBO);

    glBindVertexArray(tempVAO);

    glBindBuffer(GL_ARRAY_BUFFER, tempVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(rect),
        rect,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);
    // Obtener variable color del shader
    GLint colorLoc =
        glGetUniformLocation(shaderProgram, "uColor");
    // Enviar color
    glUniform3f(colorLoc, r, g, b);
    // Dibujar rectangulo
    glDrawArrays(GL_TRIANGLES, 0, 6);
    // Liberar memoria
    glDeleteVertexArrays(1, &tempVAO);
    glDeleteBuffers(1, &tempVBO);
}

// MOUSE
// Esta funcion se ejecuta cuando se hace click
void mouse_button_callback(
    GLFWwindow* window,
    int button,
    int action,
    int mods)
{
    if(action != GLFW_PRESS)
        return;

    double xpos, ypos;
    // Obtener posicion del mouse
    glfwGetCursorPos(window, &xpos, &ypos);

    // botones
    for(auto& b : botones)
    {
        if(clickBoton(xpos, ypos, b))
        {
            procesarBoton(b.tipo);
            return;
        }
    }

    // circulo
    if(button == GLFW_MOUSE_BUTTON_LEFT && modoCirculo)
    {
        circuloBresenham(
            (int)xpos,
            (int)ypos,
            radioCirculo
        );

        actualizarBuffer();
    }

    // Dibujar linea con click derecho
    if(button == GLFW_MOUSE_BUTTON_RIGHT && modoLinea)
    {
        // Guardar primer punto
        if(!esperandoSegundoPunto)
        {
            xInicio = (int)xpos;
            yInicio = (int)ypos;

            esperandoSegundoPunto = true;

            std::cout << "Primer punto\n";
        }
        else
        {
            // Dibujar linea al segundo click
            lineaBresenham(
                xInicio,
                yInicio,
                (int)xpos,
                (int)ypos
            );

            esperandoSegundoPunto = false;

            actualizarBuffer();

            std::cout << "Linea dibujada\n";
        }
    }
}

// MAIN

int main()
{
    // Inicializar GLFW
    glfwInit();
    // Configurar OpenGL 3.3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );
    // Crear ventana
    GLFWwindow* window = glfwCreateWindow(
        WIDTH,
        HEIGHT,
        "Paint Bresenham",
        NULL,
        NULL
    );
    // Verificar errores
    if(window == NULL)
    {
        std::cout << "Error ventana\n";

        glfwTerminate();

        return -1;
    }
    // Activar contexto OpenGL
    glfwMakeContextCurrent(window);
    // Inicializar GLAD
    if(!gladLoadGLLoader(
        (GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Error GLAD\n";

        return -1;
    }
    // Activar callback del mouse
    glfwSetMouseButtonCallback(
        window,
        mouse_button_callback
    );
    // Crear botones
    crearBotones();

    // SHADERS

    GLuint vertexShader =
        glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(
        vertexShader,
        1,
        &vertexShaderSource,
        NULL
    );

    glCompileShader(vertexShader);

    GLuint fragmentShader =
        glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(
        fragmentShader,
        1,
        &fragmentShaderSource,
        NULL
    );

    glCompileShader(fragmentShader);
    // Crear programa shader
    shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    glLinkProgram(shaderProgram);
    // Eliminar shaders temporales

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // VAO VBO

    glGenVertexArrays(1, &VAO);

    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        0,
        nullptr,
        GL_DYNAMIC_DRAW
    );

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    glPointSize(3.0f);

    // INFO

    std::cout << "\n===== BOTONES =====\n";
    std::cout << "BOTON ROJO     -> LINEA\n";
    std::cout << "BOTON VERDE    -> CIRCULO\n";
    std::cout << "BOTON AZUL     -> RELLENO\n";
    std::cout << "CUADROS RGB    -> CAMBIAR COLOR\n";
    std::cout << "BOTON BLANCO   -> BORRAR\n";
    std::cout << "AMARILLO       -> RADIO +\n";
    std::cout << "MAGENTA        -> RADIO -\n";

    // LOOP

    while(!glfwWindowShouldClose(window))
    {
        glClearColor(
            0.1f,
            0.1f,
            0.1f,
            1.0f
        );

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // botones
        for(auto& b : botones)
        {
            dibujarRectangulo(
                b.x,
                b.y,
                b.w,
                b.h,
                b.r,
                b.g,
                b.b
            );
        }

        // figuras
        GLint colorLoc =
            glGetUniformLocation(shaderProgram, "uColor");

        glUniform3f(
            colorLoc,
            colorR,
            colorG,
            colorB
        );

        glBindVertexArray(VAO);

        glDrawArrays(
            GL_POINTS,
            0,
            vertices.size() / 2
        );

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}