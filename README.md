# pdfchecker

`pdfchecker` is a command-line tool for inspecting and verifying PDF files for print production. It provides a lightweight, scriptable alternative to graphical applications like Adobe Acrobat Pro for common prepress tasks.

## Features

- **Ink Coverage Analysis**: Estimate CMYK and spot color ink coverage to prevent printing errors.
- **Color Separations**: Preview individual color channels (CMYK) and spot colors.
- **Overprint Simulation**: Visualize how overlapping inks will appear when printed.
- **Annotations**: Add text and highlight annotations to PDF files.
- **Measurements**: Calculate distances and areas within a PDF document.
- **Extensible Engine**: Built with a C++ core and Python bindings for high performance and flexibility.

## Setup and Installation

### Prerequisites

- Python 3.9 or higher
- A C++17 compatible compiler (e.g., GCC, Clang, MSVC)
- CMake 3.18 or higher

### Installation

1. **Clone the repository:**
   ```bash
   git clone https://github.com/your-username/pdfchecker.git
   cd pdfchecker
   ```

2. **Install the package:**
   For development, it is recommended to install the package in editable mode. This will build the C++ extension and install the Python package.
   ```bash
   pip install -e .
   ```

## Usage

The `pdfchecker` tool is operated through a command-line interface. You can see a full list of commands and options by running:

```bash
pdfchecker --help
```

### Examples

#### View PDF Information

To display basic information about a PDF file, use the `view` command.

```bash
pdfchecker view my_document.pdf
```

#### Preview Ink Coverage

To analyze the ink coverage on the first page of a PDF, use the `preview` command.

```bash
pdfchecker preview my_document.pdf --page 1
```

This will output the mean ink coverage for each CMYK channel. You can also export color separations as PNG images:

```bash
pdfchecker preview my_document.pdf --export-dir ./separations
```

#### Add Annotations

To add a text annotation to a PDF, use the `annotate text` subcommand.

```bash
pdfchecker annotate text my_document.pdf --text "Check this" --output annotated.pdf
```

#### Measure Distances

To measure the distance between two points on a page, use the `measure` command.

```bash
pdfchecker measure --x1 10 --y1 10 --x2 100 --y2 100 --unit mm
```

