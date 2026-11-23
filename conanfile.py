from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps


class ClientServerProject(ConanFile):
    name = "client_server_app"
    version = "1.0"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"

    def requirements(self):
        # Подключаем твою библиотеку
        self.requires("criptolib/1.0.1") 

    def layout(self):
        cmake_layout(self)