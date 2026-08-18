#include <iostream>              // Permite usar cout para mostrar mensajes en consola
#include <glad/glad.h>           // Carga las funciones modernas de OpenGL
#include <GLFW/glfw3.h>          // Permite crear ventanas y manejar OpenGL
#include "ShaderClass.h"         // Clase personalizada para manejar los shaders
#include "VAO.h"                 // Clase personalizada para manejar el VAO
#include "EBO.h"                 // Clase personalizada para manejar el EBO



// SHADER DE VÉRTICES

// Código fuente del Vertex Shader
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"void main()\n"
"{\n"
"  gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
"}\0";

// Código fuente del Fragment Shader
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"  FragColor = vec4(0.8f, 0.3f, 0.02f, 1.0f);\n"
"}\n\0";


int main()
{
        // INICIALIZAR GLFW
    
    // Inicia la biblioteca GLFW
    glfwInit();


        // CONFIGURAR LA VERSIÓN DE OPENGL
   
    // Indica que utilizaremos OpenGL versión 3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);

    // Indica que utilizaremos OpenGL versión 3.3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    // Indica que utilizaremos el perfil CORE de OpenGL
    // Esto significa que utilizaremos las funciones modernas de OpenGL
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);


       // CREAR LOS VÉRTICES
    
    // Cada vértice tiene:
    // 3 valores para posición: X, Y, Z
    // 3 valores para color:    R, G, B
    //
    // Por lo tanto, cada vértice tiene 6 valores.

    GLfloat vertices[] =
    {
        // POSICIÓN                         // COLOR
        -0.5f, -0.5f * float(sqrt(3)) / 3, 0.0f,   0.00f, 0.20f, 0.80f,

         0.5f, -0.5f * float(sqrt(3)) / 3, 0.0f,   0.00f, 0.20f, 0.80f,

         0.0f,  0.5f * float(sqrt(3)) * 2 / 3, 0.0f,   0.40f, 0.70f, 1.00f,

        -0.5f / 2, 0.5f * float(sqrt(3)) / 6, 0.0f,   0.15f, 0.45f, 0.95f,

         0.5f / 2, 0.5f * float(sqrt(3)) / 6, 0.0f,   0.15f, 0.45f, 0.95f,

         0.0f, -0.5f * float(sqrt(3)) / 3, 0.0f,   0.00f, 0.20f, 0.80f,
    };


        // ÍNDICES
       // Los índices indican qué vértices se utilizan
    // para formar cada triángulo.

    GLuint indices[] =
    {
        // Primer triángulo
        0, 3, 5,

        // Segundo triángulo
        3, 2, 4,

        // Tercer triángulo
        5, 4, 1
    };


    
    // CREAR LA VENTANA
    

    // Crea una ventana de 800x800 píxeles
    // "YoutubeOpenGL" es el título de la ventana
    GLFWwindow* window = glfwCreateWindow(
        800,
        800,
        "YoutubeOpenGL",
        NULL,
        NULL
    );


    // Comprueba si la ventana se creó correctamente
    if (window == NULL)
    {
        // Muestra un mensaje de error
        std::cout << "Failed to create GLFW" << std::endl;

        // Finaliza GLFW
        glfwTerminate();

        // Finaliza el programa indicando error
        return -1;
    }


     // CONFIGURAR EL CONTEXTO DE OPENGL
    
    // Hace que nuestra ventana sea el contexto actual de OpenGL
    glfwMakeContextCurrent(window);


        // CARGAR GLAD
    
    // Carga las funciones de OpenGL
    // GLAD permite utilizar las funciones modernas de OpenGL
    gladLoadGL();


    // Define el área de dibujo de OpenGL
    // x = 0, y = 0, ancho = 800, alto = 800
    glViewport(0, 0, 800, 800);


       // CREAR EL SHADER
  
    // Crea el programa de shaders utilizando:
    // vertex.vs -> Vertex Shader
    // fragment.fs -> Fragment Shader
    Shader shaderProgram("vertex.vs", "fragment.fs");


        // CREAR VAO
   
    // Creamos nuestro objeto VAO utilizando la clase personalizada
    VAO VAO1;

    // Activamos el VAO
    VAO1.Bind();


        // CREAR VBO
   
    // Creamos el VBO y le enviamos los datos de los vértices
    VBO VBO1(vertices, sizeof(vertices));


        // CREAR EBO
    
    // Creamos el EBO y le enviamos los índices
    EBO EBO1(indices, sizeof(indices));


        // CONFIGURAR LOS ATRIBUTOS DE LOS VÉRTICES
   
    // Atributo 0:
    // Contiene la posición X, Y, Z
    //
    // 3 valores de tipo float
    // Cada vértice ocupa 6 floats
    // Comenzamos desde la posición 0

    VAO1.LinkAttrib(
        VBO1,
        0,
        3,
        GL_FLOAT,
        6 * sizeof(float),
        (void*)0
    );


    // Atributo 1:
    // Contiene el color R, G, B
    //
    // Comienza después de los primeros 3 floats
    // que corresponden a X, Y, Z

    VAO1.LinkAttrib(
        VBO1,
        1,
        3,
        GL_FLOAT,
        6 * sizeof(float),
        (void*)(3 * sizeof(float))
    );


    // Desactivamos el VAO
    VAO1.Unbind();

    // Desactivamos el VBO
    VBO1.Unbind();

    // Desactivamos el EBO
    EBO1.Unbind();


       // CREAR VAO, VBO Y EBO MANUALMENTE

    // Aquí vuelves a crear otro VAO, VBO y EBO
    // utilizando directamente las funciones de OpenGL.
    //
    // IMPORTANTE:
    // Estos objetos NO son los mismos que VAO1, VBO1 y EBO1.

    GLuint VAO, VBO, EBO;


    // Genera un VAO
    glGenVertexArrays(1, &VAO);

    // Genera un VBO
    glGenBuffers(1, &VBO);

    // Genera un EBO
    glGenBuffers(1, &EBO);


    // Activa el VAO creado manualmente
    glBindVertexArray(VAO);


        // CONFIGURAR VBO MANUAL
    
    // Activa el VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Copia los datos de vertices a la memoria de OpenGL
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );


        // CONFIGURAR EBO MANUAL
    
    // Activa el EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    // Copia los índices a la memoria de OpenGL
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sizeof(indices),
        indices,
        GL_STATIC_DRAW
    );


        // CONFIGURAR ATRIBUTO DE POSICIÓN
    
    // Indica cómo OpenGL debe interpretar los datos
    // del VBO para el atributo 0.

    // 0 = ubicación del atributo
    // 3 = cantidad de valores (X,Y,Z)
    // GL_FLOAT = tipo de dato
    // GL_FALSE = no normalizar
    // 3*sizeof(float) = tamaño de cada vértice
    // 0 = desplazamiento inicial

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        (void*)0
    );


    // Activa el atributo de posición
    glEnableVertexAttribArray(0);


        // DESVINCULAR BUFFERS
   
    // Desvincula el VBO
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Desvincula el VAO
    glBindVertexArray(0);

    // Desvincula el EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);


       // COLOR DE FONDO
    
    // Define el color que tendrá el fondo
    // R = 0.07
    // G = 0.13
    // B = 0.17
    // A = 1.0

    glClearColor(0.07f, 0.13f, 0.17f, 1.0f);


    // Limpia la pantalla utilizando el color anterior
    glClear(GL_COLOR_BUFFER_BIT);


    // Muestra en pantalla lo que acabamos de dibujar
    glfwSwapBuffers(window);


        // BUCLE PRINCIPAL
   
    // Este bucle se ejecuta mientras la ventana esté abierta
    while (!glfwWindowShouldClose(window))
    {
        // Define nuevamente el color de fondo
        glClearColor(0.07f, 0.13f, 0.17f, 1.0f);

        // Limpia el framebuffer
        glClear(GL_COLOR_BUFFER_BIT);


        // Activa nuestro programa de shaders
        shaderProgram.Activate();


        // Activa nuestro VAO
        VAO1.Bind();


                // DIBUJAR LOS TRIÁNGULOS
       
        // GL_TRIANGLES = dibujar triángulos
        //
        // 9 = cantidad de índices que queremos utilizar
        //
        // GL_UNSIGNED_INT = tipo de dato de los índices
        //
        // 0 = comenzar desde el primer índice

        glDrawElements(
            GL_TRIANGLES,
            9,
            GL_UNSIGNED_INT,
            0
        );


        // Intercambia el buffer trasero con el delantero
        // para mostrar la imagen en pantalla
        glfwSwapBuffers(window);


        // Procesa eventos de la ventana
        // como teclado, mouse, cerrar ventana, etc.
        glfwPollEvents();
    }

    // LIBERAR MEMORIA
 

    // Elimina el VAO personalizado
    VAO1.Delete();

    // Elimina el VBO personalizado
    VBO1.Delete();

    // Elimina el EBO personalizado
    EBO1.Delete();

    // Elimina el programa de shaders
    shaderProgram.Delete();


    // Destruye la ventana
    glfwDestroyWindow(window);


    // Finaliza GLFW
    glfwTerminate();


    // Indica que el programa terminó correctamente
    return 0;
}