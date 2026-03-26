#pragma once
#include <cassert>

#if defined(SpectralUplifting_PLATFORM_APPLE)
    #include <OpenGL/gl.h>
#else
    #include <GL/gl.h>
#endif

#define IMGUI_IMPL_OPENGL_LOADER_GLAD
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "implot.h"
#include "GLFW/glfw3.h"

struct Window
{
    Window()
    {
        assert(glfwInit());

        window = glfwCreateWindow(1500, 950, "Spectral Uplifting Dashboard", nullptr, nullptr);
        if (!window)
        {
            glfwTerminate();
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImGui::GetIO();

        ImGui::StyleColorsDark();
        ImGui_ImplGlfw_InitForOpenGL(window, true);

        #if defined(SpectralUplifting_PLATFORM_APPLE)
            const char* glslVersion = "#version 150";
        #else
            const char* glslVersion = "#version 130";
        #endif
        
        ImGui_ImplOpenGL3_Init(glslVersion);
    }

    ~Window()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();

        glfwDestroyWindow(window);
        glfwTerminate();
    }

    static void Poll()
    {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }


    static bool ShouldClose()
    {
        return glfwWindowShouldClose(window);
    }


    static void Render()
    {
        ImGui::End();
        ImGui::Render();


        int displayW = 0;
        int displayH = 0;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);
        glClearColor(0.08f, 0.09f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }
private:
    inline static GLFWwindow* window;
};
