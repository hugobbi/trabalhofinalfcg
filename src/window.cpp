#include <cstdio>
#include <cstdlib>

#include <glad/glad.h>

#include "window.h"

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define SCREEN_TITLE "INF01047 - Samuel, o Destruidor de Asteroides"

// =========================
// Funções chamadas pela GLFW
// =========================

static Controls* ControlsOf(GLFWwindow* window)
{
    return static_cast<Controls*>(glfwGetWindowUserPointer(window));
}

// Um erro da própria GLFW
static void ErrorCallback(int, const char* description)
{
    fprintf(stderr, "ERROR: GLFW: %s\n", description);
}

// A janela mudou de tamanho. O framebuffer é a região de memória onde ficam os
// pixels da imagem, e desenhamos em toda ela. É o "Viewport Mapping" visto em
// aula.
static void FramebufferSizeCallback(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

static void KeyCallback(GLFWwindow* window, int key, int, int action, int)
{
    Controls* controls = ControlsOf(window);
    const bool held = action != GLFW_RELEASE;
    const bool pressed = action == GLFW_PRESS;

    switch (key)
    {
        case GLFW_KEY_W:            controls->forward  = held; break;
        case GLFW_KEY_S:            controls->backward = held; break;
        case GLFW_KEY_A:            controls->left     = held; break;
        case GLFW_KEY_D:            controls->right    = held; break;
        case GLFW_KEY_LEFT_SHIFT:   controls->up       = held; break;
        case GLFW_KEY_LEFT_CONTROL: controls->down     = held; break;

        case GLFW_KEY_ENTER:
        case GLFW_KEY_KP_ENTER:     controls->start            |= pressed; break;
        case GLFW_KEY_P:            controls->pause            |= pressed; break;
        case GLFW_KEY_ESCAPE:       controls->escape           |= pressed; break;
        case GLFW_KEY_H:            controls->toggleInfo       |= pressed; break;
        case GLFW_KEY_M:            controls->toggleSound      |= pressed; break;
        case GLFW_KEY_F:            controls->toggleFullScreen |= pressed; break;
        case GLFW_KEY_R:            controls->reloadShaders    |= pressed; break;
        case GLFW_KEY_LEFT:         controls->sensitivity      -= held;    break;
        case GLFW_KEY_RIGHT:        controls->sensitivity      += held;    break;
    }
}

// Se o foco vai e volta entre dois quadros, como pode acontecer ao entrar na
// tela cheia, é como se não tivesse saído
static void WindowFocusCallback(GLFWwindow* window, int focused)
{
    ControlsOf(window)->lostFocus = !focused;
}

static void MouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT)
    {
        return;
    }

    // Um toque rápido no trackpad pode apertar e soltar o botão entre dois
    // quadros. O clique fica anotado em "clicked" até o jogo ler.
    Controls* controls = ControlsOf(window);
    controls->shoot = action == GLFW_PRESS;
    controls->clicked |= action == GLFW_PRESS;
}

// O movimento é a diferença para a posição anterior. Quando a janela muda, o
// cursor pode saltar, e a primeira posição serve só de referência.
static bool g_forget_cursor = true;

static void CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    static double last_x, last_y;
    if (g_forget_cursor)
    {
        last_x = xpos;
        last_y = ypos;
        g_forget_cursor = false;
    }

    Controls* controls = ControlsOf(window);
    controls->mouseX += xpos - last_x;
    controls->mouseY += ypos - last_y;
    last_x = xpos;
    last_y = ypos;
}

// =========================
// Janela
// =========================

// Encerra o programa com uma mensagem
static void Fail(const char* message)
{
    fprintf(stderr, "ERROR: %s\n", message);
    glfwTerminate();
    std::exit(EXIT_FAILURE);
}

GLFWwindow* OpenWindow(Controls* controls)
{
    glfwSetErrorCallback(ErrorCallback);
    if (!glfwInit())
    {
        Fail("glfwInit() failed.");
    }

    // OpenGL 3.3 ou superior, no perfil "core": só as funções modernas
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    #ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    #endif

    // Quatro amostras por pixel, para suavizar o contorno dos modelos (antialiasing)
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_TITLE, NULL, NULL);
    if (!window)
    {
        Fail("glfwCreateWindow() failed.");
    }

    // As chamadas OpenGL passam a desenhar nesta janela. A GLAD encontra os
    // endereços das funções da OpenGL na placa de vídeo.
    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc) glfwGetProcAddress);
    printf("GPU: %s, %s, OpenGL %s, GLSL %s\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER),
           glGetString(GL_VERSION), glGetString(GL_SHADING_LANGUAGE_VERSION));

    // Um quadro por atualização da tela, para não renderizar quadros à toa
    glfwSwapInterval(1);

    // Em telas Retina o framebuffer é maior que a janela, então perguntamos o
    // seu tamanho em vez de usar o da janela.
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    FramebufferSizeCallback(window, width, height);

    glfwSetWindowUserPointer(window, controls);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, CursorPosCallback);
    glfwSetWindowFocusCallback(window, WindowFocusCallback);

    return window;
}

void CaptureMouse(GLFWwindow* window, bool capture)
{
    const int mode = capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL;
    if (glfwGetInputMode(window, GLFW_CURSOR) != mode)
    {
        glfwSetInputMode(window, GLFW_CURSOR, mode);
        g_forget_cursor = true;
    }
}

static GLFWmonitor* MonitorAt(int x, int y)
{
    int count;
    GLFWmonitor** monitors = glfwGetMonitors(&count);
    for (int i = 0; i < count; ++i)
    {
        int left, top;
        glfwGetMonitorPos(monitors[i], &left, &top);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        if (x >= left && x < left + mode->width && y >= top && y < top + mode->height)
        {
            return monitors[i];
        }
    }
    return glfwGetPrimaryMonitor();
}

void ToggleFullScreen(GLFWwindow* window)
{
    static int x, y, width, height; // lugar da janela, para onde ela volta
    if (glfwGetWindowMonitor(window) != NULL)
    {
        glfwSetWindowMonitor(window, NULL, x, y, width, height, GLFW_DONT_CARE);
    }
    else
    {
        glfwGetWindowPos(window, &x, &y);
        glfwGetWindowSize(window, &width, &height);
        GLFWmonitor* monitor = MonitorAt(x + width/2, y + height/2);
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    }
    g_forget_cursor = true;
}

void ClearEvents(Controls* controls)
{
    controls->clicked = false;
    controls->start = false;
    controls->pause = false;
    controls->escape = false;
    controls->lostFocus = false;
    controls->toggleInfo = false;
    controls->toggleSound = false;
    controls->toggleFullScreen = false;
    controls->reloadShaders = false;
    controls->sensitivity = 0;
    controls->mouseX = 0.0f;
    controls->mouseY = 0.0f;
}
