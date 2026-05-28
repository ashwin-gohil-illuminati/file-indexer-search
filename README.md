<h1 align="center">File Indexer and Search</h1>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white" alt="C++ Badge"/>
  <img src="https://img.shields.io/badge/Linux_System_Programming-FCC624?style=for-the-badge&logo=linux&logoColor=black" alt="Linux System Programming Badge"/>
</p>

## 🚀 Description
**File Indexer and Search** is a high-performance, local command-line utility built in C++ designed to rapidly map, index, and query file systems. Engineered to handle deep and extensive directory structures safely, it bypasses traditional recursive methods in favor of an optimized breadth-first search (BFS) approach.

The tool not only catalogs file paths but also performs on-the-fly metadata extraction, organizing the data into a custom range-mapped index.

This allows the built-in interactive search engine to deliver near-instantaneous results using exact, partial, and tokenized keyword matching.

## ⚙️ Core Architecture & Workflow

This indexer avoids deep recursive calls—which can cause stack overflows—by using an iterative **Breadth-First Search (BFS)**. The workflow operates in five distinct phases:

**1. Level-by-Level Traversal (BFS)**
Instead of diving deep into one folder, the program maps the file system horizontally. It finds all Level 1 folders, then Level 2, and so on, storing the paths in a depth-mapped hash map (`mapDir`).
* **System Calls:** `opendir()`, `readdir()`, `closedir()`.
* **Key Functions:** `firstPass()`, `getContentsCaller()`.

**2. On-the-Fly Metadata Extraction**
While crawling directories, the program asks the OS for physical file attributes. It separates files from directories and records critical data like file size (`st_size`) and modification times (`st_ctime`).
* **System Calls:** `stat()` (populates `struct stat`), `DT_DIR`.
* **Key Functions:** `getContents()` populates the custom `FileMeta` and `DirMeta` structures.

**3. Data Flattening & Lexicographical Sorting**
Once the crawl is complete, the multi-level directory map is flattened into a single array. The program then sorts this array alphabetically, prioritizing the *actual file name* (the string after the final `/`) rather than the full path.
* **Key Concept:** Lexicographical sorting is a mandatory setup for the next indexing phase.
* **Key Functions:** `mergeIndividualVectors()`, `sortTheFilePathVector()`, `lexicalFileComparatorFunction()`.

**4. Fast-Lookup Indexing (O(1) Range Mapping)**
To avoid scanning the entire database during a search, the program creates a "table of contents". Because the file array is now alphabetically sorted, the program maps the starting letter of each file to its exact start and end indices in the array. 
* **Key Concept:** If a user searches for "data.txt", the program only searches the 'd' section of the array.
* **Key Functions:** `createFileIndexMap()`.

**5. Hybrid Interactive Search**
The search engine utilizes the fast-lookup index to instantly locate the relevant chunk of files. It then splits both the file names and the user's query into smaller tokens to support exact matches, partial keyword matches, and out-of-order sequence matching.
* **Key Concept:** Tokenization and substring sequence matching.
* **Key Functions:** `interactiveSearchHybrid()`.

---

## 📋 Prerequisites
* A POSIX-compliant operating system (Linux, macOS, Unix) due to the use of system headers like `<dirent.h>` and `<sys/stat.h>`.
* A C++ compiler supporting C++17 or later (e.g., `g++` or `clang++`).

## 💡 Usage 
Once executed, the program will complete its indexing passes and automatically drop you into the interactive search mode. 

> **Configuration Note:** The target root directory is currently defined within the source code (`rootDirPath = "/home/illuminati/"`). Modify this string variable in the class definition to point to your desired starting directory before compiling.

* **To search for a file:** Type the file name or a partial keyword.
* **To search for a directory:** Append a trailing slash `/` to your query (e.g., `projects/`).
* **To exit:** Type `exit`.

### Example Output
```text
Hybrid interactive search started. Type 'exit' to quit.

Enter directory (with trailing slash) or filename to search: config
/home/illuminati/system/config.json
/home/illuminati/projects/app_config.yml

Enter directory (with trailing slash) or filename to search: data/
/home/illuminati/documents/data/
/home/illuminati/downloads/data/
