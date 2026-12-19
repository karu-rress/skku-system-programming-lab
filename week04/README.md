# Week 4: File I/O

**Add line numbers using Unix File I/O**
- Download `Aladdin.txt` file in your directory
  ```bash
  $ wget https://www.fpx.de/fp/Disney/Scripts/Aladdin.txt
  ```
- Create `Aladdin.txt.no` file which has line numbers preceding all text lines
  - Format: Number Space | Space Text (i.e. transform "line" to "number | line")
  - No new line at the end of file, both files should have the same number of lines
- The executable receives an argument that is a filename that ends with `.txt`
- The number of lines can be represented as an `unsigned long long int`

**Precautions:**  
- Only use Unix File I/O (`open()`, `close()`, `read()`, `write()`)
- Don't use other functions like `scanf()`, `printf()`, `fopen()`, `itoa()`, etc.
