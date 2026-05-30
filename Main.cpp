// LIBRERIAS

/* 
  Librerías y dependencias:
  - Dear ImGui: interfaz gráfica immediate-mode.
  - imgui_impl_glfw / imgui_impl_opengl3: bindings para GLFW y OpenGL.
  - glad: cargador de funciones OpenGL moderno.
  - GLFW: creación de ventana y manejo de entrada (mouse/teclado).
  - STL: utilidades C++ (iostream, vector, string, cmath).
*/
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
// GLAD permite usar funciones modernas de OpenGL
#include <glad/glad.h>

// GLFW se usa para crear la ventana y manejar mouse/teclado
#include <GLFW/glfw3.h>

#include <iostream>
#include <vector>
#include <cmath>
#include <string>

/* 
  Variables globales:
  - Dimensiones de ventana.
  - Objetos OpenGL (VAO, VBO, shaderProgram).
  - Estado de la aplicación (modo dibujo, color actual, radio, arrastre, etc.).
  Mantener simples y accesibles desde callbacks.
*/
const int WIDTH = 1400;
const int HEIGHT = 900;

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

/* 
  Estructuras y enums:
  - ShapeType: tipo de forma (línea o círculo).
  - Shape: representa una forma con sus propiedades (coordenadas, radio, color, relleno).
  Se almacena en el vector `shapes`.
*/
enum ShapeType { SHAPE_LINE = 0, SHAPE_CIRCLE = 1 };

struct Shape
{
    ShapeType type;
    int x0, y0, x1, y1; // line endpoints or circle center (x0,y0) ; x1,y1 unused for circle
    int radius;
    float cr, cg, cb;
    bool fill;
    std::string name;
};

std::vector<Shape> shapes;
int selectedShape = -1;

/* 
  Variables globales (OpenGL y estado de la aplicación):
  - VAO/VBO: objetos de buffer para dibujar puntos.
  - shaderProgram: programa GLSL.
  - Variables de estado para dibujar (modo, colorActual[], radio, arrastre).
*/
GLuint VAO, VBO;
GLuint shaderProgram;

// Estados de dibujo
bool esperandoSegundoPunto = false;
int xInicio = 0;
int yInicio = 0;
bool modoLinea = true;
bool modoCirculo = false;
bool rellenarCirculo = false;
float colorActual[3] = { 1.0f, 1.0f, 1.0f };
int radioCirculo = 50;

// Dragging
bool dragging = false;
int dragIndex = -1;
int dragLastX = 0;
int dragLastY = 0;

/* 
  Conversión de coordenadas:
  - convertirX/convertirY convierten coordenadas en píxeles de la ventana
    a coordenadas normalizadas OpenGL [-1,1] en X e invertir Y para OpenGL.
  - Estas funciones se usan al construir los vértices que subimos al VBO.
*/
float convertirX(int x)
{
    return (2.0f * x) / WIDTH - 1.0f;
}
float convertirY(int y)
{
    return 1.0f - (2.0f * y) / HEIGHT;
}

/* 
  RASTERIZADORES (Bresenham):
  - Implementación de Bresenham para líneas y para círculos.
  - Las funciones escriben puntos en un vector temporal `dest` como pares (x,y)
    ya convertidos a coordenadas OpenGL mediante `agregarPuntoA`.
  - La versión de círculo soporta relleno escribiendo líneas horizontales.
*/

/* Agrega un punto convertido al vector destino. */
inline void agregarPuntoA(std::vector<float>& dest, int x, int y)
{
    dest.push_back(convertirX(x));
    dest.push_back(convertirY(y));
}

/* Bresenham para líneas: itera los puntos entre (x0,y0) y (x1,y1). */
void rasterLineaBresenhamA(std::vector<float>& dest, int x0, int y0, int x1, int y1)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true)
    {
        // Añadir el punto actual
        agregarPuntoA(dest, x0, y0);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

/* Dibuja una línea horizontal llenando puntos (para rellenar círculos). */
void lineaHorizontalA(std::vector<float>& dest, int x1, int x2, int y)
{
    for (int x = x1; x <= x2; x++)
        agregarPuntoA(dest, x, y);
}

/* Añade los 8 octantes del círculo; si `fill` está activo,
   genera líneas horizontales para rellenar. */
void dibujarOctantesA(std::vector<float>& dest, int xc, int yc, int x, int y, bool fill)
{
    if (fill)
    {
        lineaHorizontalA(dest, xc - x, xc + x, yc + y);
        lineaHorizontalA(dest, xc - x, xc + x, yc - y);
        lineaHorizontalA(dest, xc - y, xc + y, yc + x);
        lineaHorizontalA(dest, xc - y, xc + y, yc - x);
    }
    else
    {
        agregarPuntoA(dest, xc + x, yc + y);
        agregarPuntoA(dest, xc - x, yc + y);
        agregarPuntoA(dest, xc + x, yc - y);
        agregarPuntoA(dest, xc - x, yc - y);
        agregarPuntoA(dest, xc + y, yc + x);
        agregarPuntoA(dest, xc - y, yc + x);
        agregarPuntoA(dest, xc + y, yc - x);
        agregarPuntoA(dest, xc - y, yc - x);
    }
}

/* Bresenham para círculos. `r` radio, `fill` indica si rellenar. */
void rasterCirculoBresenhamA(std::vector<float>& dest, int xc, int yc, int r, bool fill)
{
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;
    while (y >= x)
    {
        dibujarOctantesA(dest, xc, yc, x, y, fill);
        x++;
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

/* 
  Dibuja una Shape subiendo sus vértices al VBO y realizando glDrawArrays de puntos.
  - Se genera un vector temporal `tmp` con puntos convertidos a coordenadas OpenGL.
  - Se sube al buffer y se dibuja con el color de la shape.
*/
void drawShapeWithVBO(const Shape& s, GLint colorLoc)
{
    std::vector<float> tmp;
    if (s.type == SHAPE_LINE)
        rasterLineaBresenhamA(tmp, s.x0, s.y0, s.x1, s.y1);
    else
        rasterCirculoBresenhamA(tmp, s.x0, s.y0, s.radius, s.fill);

    if (tmp.empty()) return;

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, tmp.size() * sizeof(float), tmp.data(), GL_DYNAMIC_DRAW);

    // Enviar color y dibujar
    glUniform3f(colorLoc, s.cr, s.cg, s.cb);
    glDrawArrays(GL_POINTS, 0, (GLsizei)(tmp.size() / 2));
}

/* 
  Funciones para agregar shapes al vector principal.
  - addCircleShape / addLineShape encapsulan creación de Shape.
*/
void addCircleShape(int xc, int yc, int r, float cr_, float cg_, float cb_, bool fill)
{
    Shape s;
    s.type = SHAPE_CIRCLE;
    s.x0 = xc; s.y0 = yc;
    s.radius = r;
    s.cr = cr_; s.cg = cg_; s.cb = cb_;
    s.fill = fill;
    s.name = "Círculo";
    shapes.push_back(s);
}

void addLineShape(int x0, int y0, int x1, int y1, float cr_, float cg_, float cb_)
{
    Shape s;
    s.type = SHAPE_LINE;
    s.x0 = x0; s.y0 = y0;
    s.x1 = x1; s.y1 = y1;
    s.radius = 0;
    s.cr = cr_; s.cg = cg_; s.cb = cb_;
    s.fill = false;
    s.name = "Línea";
    shapes.push_back(s);
}

/* 
  Detección de si un punto de pantalla está sobre una shape:
  - Para círculos: distancia al centro.
  - Para líneas: distancia punto-segmento con umbral (thresh).
  Usado para selección/arrastre.
*/
bool pointInShape(int px, int py, const Shape& s)
{
    if (s.type == SHAPE_CIRCLE)
    {
        int dx = px - s.x0;
        int dy = py - s.y0;
        return dx*dx + dy*dy <= s.radius * s.radius;
    }
    else // línea: distancia punto-segmento
    {
        float x0 = (float)s.x0, y0 = (float)s.y0, x1 = (float)s.x1, y1 = (float)s.y1;
        float px_f = (float)px, py_f = (float)py;
        float dx = x1 - x0, dy = y1 - y0;
        float len2 = dx*dx + dy*dy;
        float t = (len2 > 0.0f) ? ((px_f - x0) * dx + (py_f - y0) * dy) / len2 : -1.0f;
        float closestX, closestY;
        if (t < 0.0f) { closestX = x0; closestY = y0; }
        else if (t > 1.0f) { closestX = x1; closestY = y1; }
        else { closestX = x0 + t * dx; closestY = y0 + t * dy; }
        float ddx = px_f - closestX, ddy = py_f - closestY;
        float dist2 = ddx*ddx + ddy*ddy;
        const float thresh = 6.0f; // píxeles de tolerancia para seleccionar línea
        return dist2 <= (thresh * thresh);
    }
}

/* 
  Callbacks de mouse corregidos y priorizando ImGui:
  - Primero se reenvía el evento a ImGui para que procese widgets.
  - Si ImGui desea capturar el mouse (io.WantCaptureMouse) devolvemos sin tocar la escena.
  - Si ImGui no lo captura, procesamos la lógica de la aplicación (crear shapes, seleccionar, arrastrar).
*/

/* mouse_button_callback:
   - Llamada cuando se presiona/levanta un botón del ratón.
   - Se entrega primero a ImGui_ImplGlfw_MouseButtonCallback(...) para que ImGui actualice su estado interno.
   - Luego, si ImGui no captura el mouse, la aplicación procesa creación/selección/arrastre de shapes.
*/
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    // Forward del evento a ImGui primero para que pueda consumirlo.
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

    ImGuiIO& io = ImGui::GetIO();
    // Si ImGui quiere capturar el ratón, no procesamos la acción en la escena.
    if (io.WantCaptureMouse)
        return;

    // Obtener posición actual del cursor
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (action == GLFW_PRESS)
    {
        // Creación de círculo con click izquierdo (si está activo el modo círculo)
        if (button == GLFW_MOUSE_BUTTON_LEFT && modoCirculo)
        {
            addCircleShape((int)xpos, (int)ypos, radioCirculo,
                           colorActual[0], colorActual[1], colorActual[2],
                           rellenarCirculo);
            return;
        }

        // Intentar seleccionar / iniciar drag (top-most first)
        for (int i = (int)shapes.size() - 1; i >= 0; --i)
        {
            if (pointInShape((int)xpos, (int)ypos, shapes[i]))
            {
                dragging = true;
                dragIndex = i;
                dragLastX = (int)xpos;
                dragLastY = (int)ypos;
                selectedShape = i;
                return;
            }
        }

        // Si no se inició drag y es clic derecho en modo línea, flujo de dos clicks
        if (button == GLFW_MOUSE_BUTTON_RIGHT && modoLinea)
        {
            if (!esperandoSegundoPunto)
            {
                xInicio = (int)xpos;
                yInicio = (int)ypos;
                esperandoSegundoPunto = true;
            }
            else
            {
                addLineShape(xInicio, yInicio, (int)xpos, (int)ypos,
                             colorActual[0], colorActual[1], colorActual[2]);
                esperandoSegundoPunto = false;
            }
        }
    }
    else if (action == GLFW_RELEASE)
    {
        // Finalizar drag si corresponde
        if (dragging && dragIndex >= 0)
        {
            dragging = false;
            dragIndex = -1;
        }
    }
}

/* cursor_position_callback:
   - Forward a ImGui para que maneje interacciones que implican movimiento (ej. color picker arrastrable).
   - Si ImGui captura el mouse, NO mover la escena.
   - Si se está arrastrando una shape en la escena, actualizar sus coordenadas.
*/
void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    // Forward del evento de movimiento a ImGui primero.
    ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);

    ImGuiIO& io = ImGui::GetIO();
    // Si ImGui quiere capturar el ratón (ej. al mover sliders, color picker, arrastrar ventana),
    // no procesamos movimiento para la escena.
    if (io.WantCaptureMouse)
        return;

    // Solo procesar si estamos en estado de arrastre en la escena
    if (!dragging || dragIndex < 0)
        return;

    int mx = (int)xpos;
    int my = (int)ypos;
    int dx = mx - dragLastX;
    int dy = my - dragLastY;
    if (dx == 0 && dy == 0) return;

    Shape& s = shapes[dragIndex];
    s.x0 += dx; s.y0 += dy;
    if (s.type == SHAPE_LINE)
    {
        s.x1 += dx; s.y1 += dy;
    }

    dragLastX = mx;
    dragLastY = my;
}

/* 
  Inicialización principal:
  - GLFW: crear ventana y contexto OpenGL.
  - GLAD: cargar funciones OpenGL (IMPORTANTE: debe llamarse después de glfwMakeContextCurrent).
  - ImGui: crear contexto, inicializar bindings (GLFW + OpenGL3) y aplicar estilo oscuro/modernizado.
  - Shaders: compilación y linkado de vertex/fragment shaders.
  - VAO/VBO: crear y configurar atributos para dibujar puntos que representan las formas rasterizadas.
*/
int main()
{
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Paint Bresenham", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Error GLAD\n";
        return -1;
    }

    /* Inicialización de ImGui:
       - Crear contexto ImGui y configurar estilo moderno y oscuro.
       - Inicializar bindings para GLFW y OpenGL3.
    */
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // Estilo 
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 12.0f;
    style.FrameRounding = 8.0f;
    style.GrabRounding = 8.0f;
    style.ScrollbarRounding = 8.0f;
    style.ChildRounding = 8.0f;
    ImGui::StyleColorsDark();

    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Callbacks
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);

    /* Creación de shaders:
       - Compilar vertex y fragment, linkar en shaderProgram.
       - No hay manejo extenso de errores aquí (se asume que compilan correctamente).
    */
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    /* Configuración VAO y VBO:
       - Se crea un VAO y un VBO vacío. Cada shape sube sus vértices temporalmente antes de dibujar.
       - El atributo 0 contiene vec2 posición (x,y) en coordenadas normalizadas.
    */
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glPointSize(3.0f);

    /* Bucle principal (render loop):
       - Nuevo frame ImGui.
       - Construcción de la interfaz (Panel de Herramientas y Shapes Editor).
       - Render de la escena OpenGL (limpiar pantalla y dibujar shapes con drawShapeWithVBO).
       - Render ImGui sobre la escena.
       - Swap buffers y poll events.
    */
    while (!glfwWindowShouldClose(window))
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // PANEL LATERAL: Panel de Herramientas
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(700, 800), ImGuiCond_FirstUseEver);
        ImGui::Begin("Panel de Herramientas", nullptr, ImGuiWindowFlags_NoCollapse);

        // Herramienta (botones ImGui)
        ImGui::Text("Herramienta activa");
        if (ImGui::Button("Línea", ImVec2(140, 40))) { modoLinea = true; modoCirculo = false; }
        ImGui::SameLine();
        if (ImGui::Button("Círculo", ImVec2(140, 40))) { modoLinea = false; modoCirculo = true; }

        ImGui::Separator();

        // Color picker 
        ImGui::Text("Paleta de color");
        ImGui::ColorPicker3("##picker", colorActual,
            ImGuiColorEditFlags_DisplayRGB |
            ImGuiColorEditFlags_DisplayHex |
            ImGuiColorEditFlags_PickerHueWheel
        );

        // Vista previa del color seleccionado
        ImGui::Separator();
        ImGui::Text("Vista previa");
        ImGui::ColorButton("##preview", ImVec4(colorActual[0], colorActual[1], colorActual[2], 1.0f),
                           ImGuiColorEditFlags_NoTooltip, ImVec2(150, 40));

        ImGui::Separator();

        // Relleno y radio
        ImGui::Checkbox("Rellenar círculo", &rellenarCirculo);
        ImGui::SliderInt("Radio del círculo", &radioCirculo, 5, 300);

        ImGui::Separator();

        // Acciones
        if (ImGui::Button("Borrar Todo", ImVec2(200, 40)))
        {
            shapes.clear();
            selectedShape = -1;
        }

        ImGui::Separator();

        // Estadísticas e información
        ImGui::Text("Formas creadas: %d", (int)shapes.size());
        ImGui::Text("Herramienta activa: %s", modoLinea ? "Línea" : "Círculo");

        ImGui::End();

        // Shapes Editor (mantener editor)
        ImGui::Begin("Shapes Editor");
        for (int i = 0; i < (int)shapes.size(); i++)
        {
            std::string label = shapes[i].name + " " + std::to_string(i);
            if (ImGui::Selectable(label.c_str(), selectedShape == i)) selectedShape = i;
        }
        if (selectedShape >= 0 && selectedShape < (int)shapes.size())
        {
            Shape &s = shapes[selectedShape];
            ImGui::Separator();
            ImGui::Text("Editar forma seleccionada:");
            ImGui::ColorEdit3("Color", &s.cr);
            if (s.type == SHAPE_CIRCLE)
            {
                ImGui::SliderInt("Radio", &s.radius, 1, 500);
                ImGui::Checkbox("Relleno", &s.fill);
            }
            else
            {
                ImGui::InputInt2("P0 (x,y)", &s.x0);
                ImGui::InputInt2("P1 (x,y)", &s.x1);
            }
            if (ImGui::Button("Eliminar seleccionada")) { shapes.erase(shapes.begin() + selectedShape); selectedShape = -1; }
            ImGui::SameLine();
            if (ImGui::Button("Traer al frente") && selectedShape >= 0 && selectedShape < (int)shapes.size()-1) { std::swap(shapes[selectedShape], shapes[selectedShape+1]); selectedShape++; }
            ImGui::SameLine();
            if (ImGui::Button("Enviar atrás") && selectedShape > 0) { std::swap(shapes[selectedShape], shapes[selectedShape-1]); selectedShape--; }
        }
        ImGui::End();

        // RENDER ESCENA (OpenGL)
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shaderProgram);

        // Dibujar shapes: cada forma sube su VBO temporal y se dibuja
        GLint colorLoc = glGetUniformLocation(shaderProgram, "uColor");
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        for (const auto &s : shapes) drawShapeWithVBO(s, colorLoc);

        // Render ImGui encima de la escena
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // CLEANUP ImGui y GLFW
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}