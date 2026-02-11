# Saynaa Packages

Welcome to the official repository for **Saynaa** programming language packages. This collection serves as a central hub for standard libraries, community contributions, and extension modules designed to enhance your Saynaa development experience.

## 📂 Repository Structure

The repository represents a workspace for all official packages.

*   **`packages/`**: Contains the source code for individual packages. Each subdirectory here represents a standalone package.
*   **`common/`**: specifically for native APIs and shared C headers used across packages.
*   **`test/`**: Contains test files (e.g., `.sa` files) to verify package functionality.
*   **`util/`**: Build utilities and makefile helpers.

## 📦 Available Packages

Currently, the repository includes:

*   **`hello`**: A sample package demonstrating the package structure and native bindings.

## 🛠️ Building Packages

We use `make` to manage builds across the repository.

### Prerequisites

*   **Saynaa Language**: Ensure `saynaa` is installed and in your PATH. You can find the interpreter repository at [mahdiware/saynaa.lang](https://github.com/mahdiware/saynaa.lang).
*   **Make**: Standard GNU Make.
*   **C Compiler**: (e.g., GCC or Clang) for compiling native extensions.

### Build Commands

To build all packages in the repository:

```bash
make all
```

To build a specific package (e.g., `hello`):

```bash
make hello
```

To clean all build artifacts:

```bash
make clean
```

## � Running Tests

You can run the test scripts provided in the `test/` directory to verify the packages. For example, to test the `hello` package:

```bash
saynaa test/hello/main.sa
```

Expected output:

```text
Enter your name: Mahdiware
Hello Mahdiware!, How are you!
```

## �🧩 Creating a New Package

To add a new package to this repository, follow the structure of the `hello` package:

1.  **Create a folder** in `packages/<your-package-name>`.
2.  **Add a `package.toml`** configuration file:
    ```toml
    [package]
    name = "your-package-name"
    version = "0.1.0"
    description = "Description of your package"
    ```
3.  **Include your source code** in a `src/` directory.
4.  **Add a `Makefile`** that references the common build utilities.

## 🤝 Contributing

We welcome contributions from the community! Whether you want to add a new package, improve an existing one, or fix bugs.

Please check [CONTRIBUTING.md](CONTRIBUTING.md) for details on how to propose changes and submit Pull Requests.

## 📄 License

This project is licensed under the terms found in the [LICENSE](LICENSE) file.