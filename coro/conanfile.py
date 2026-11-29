from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps
from conan.tools.env import Environment


class mypkgRecipe(ConanFile):
    name = "mypkg"
    version = "0.1"
    package_type = "library"

    # Optional metadata
    license = "<Put the package license here>"
    author = "<Put your name here> <And your email here>"
    url = "<Package recipe repository url here, for issues about the package>"
    description = "<Description of mypkg package here>"
    topics = ("<Put some tag here>", "<here>", "<and here>")

    # Binary configuration
    settings = "os", "compiler", "build_type", "arch"

    requires = [
        'error_support/[^1.2.1]',
    ]

    tool_requires = [
        'cmake_scripts/[^1.6.1]',
        'cmake/[^4]',
    ]

    test_requires = [
        'catch2/[^3.16.1]',
        'rapidcheck/cci.20231215',
    ]

    options = {
        "shared": [True, False], "fPIC": [True, False]
    }
    default_options = {
        "shared": False, "fPIC": True
    }

    # Sources are located in the same place as this recipe, copy them to the recipe
    exports_sources = "CMakeLists.txt", "source/*", "header/*"

    def config_options(self):
        if self.settings.os == "Windows":
            self.options.rm_safe("fPIC")

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def layout(self):
        cmake_layout(self)

    def generate(self):
        deps = CMakeDeps(self)
        deps.build_context_activated = ['cmake_scripts']
        deps.build_context_build_modules = ['cmake_scripts']
        deps.generate()

        tc = CMakeToolchain(self)
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

        env = Environment()
        env.define('CTEST_OUTPUT_ON_FAILURE', '1')
        vars = env.vars(self)
        with vars.apply():
            cmake.test()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.libs = ["mypkg"]
