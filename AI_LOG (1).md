# AI Usage Log

**Project:** UPI ID Directory (hash table with chaining), Capstone AAT, 1BAI303
**AI tool used:** Claude (claude.ai chat)

Every prompt from the chat is listed below in the order it was sent. Prompts that were only a screenshot or a link are described in brackets. The last column is for the team to fill in with what they changed or fixed themselves. Each member must be able to explain every line of the code in the viva.

## Prompts

| # | Prompt (as sent) | What the AI produced | What we changed / fixed ourselves |
|---|------------------|----------------------|------------------------------------|
| 1 | _[Screenshot of the Capstone AAT assignment sheet]_ "make a project for upi id" | A menu-driven C program using a hash table with chaining (`upi_directory.c`), a README and an AI log template. The code was compiled and tested | |
| 2 | _[Screenshot of VS Code errors: cannot open source file "stdio.h", "stdlib.h", "string.h", "ctype.h"]_ | Explained that VS Code could not find a C compiler, with install steps for Windows, macOS and Linux | |
| 3 | _[Screenshot of PowerShell: `pacman` is not recognized]_ | Explained that `pacman` only exists inside MSYS2, with steps to install MSYS2, install gcc, add it to PATH and select IntelliSense | |
 `report` + `main`) and wrote `TEAM_PLAN.md`. Pointed out the assignment allows at most 3 students per group |
  || 4 | "this will make the error solve?" | Confirmed the steps would fix the red errors and suggested "Developer: Reload Window" if some remained | |


| 8 | "give me the web application folder for this project" | A web visualiser (`index.html`, `style.css`, `app.js`) with its own hand-written hash table with chaining | |
| 9 | _[Screenshot of a GitHub Actions warning: Node.js 20 is deprecated, `actions/upload-artifact@v4`]_ | Explained it was a warning, not an error, and suggested updating `upload-artifact` to `v6` in the workflow file | |
| 10 | "how to get the url for viewing the project" | Explained the repo URL and the GitHub Pages URL, and how to turn Pages on | |
| 11 | "your site is live at?" | Explained that the URL is shown in Settings → Pages and gave the URL pattern | |
| 12 | "https://github.com/rensondsilvafocus-art/Capstone-Project.git" | Gave the repo link without `.git` and the likely Pages URL | |
| 13 | "https://github.com/rensondsilvafocus-art/Capstone-Project" | Looked at the public repo page, gave the commits link, and noted which files were or were not pushed | |
| 14 | _[Screenshot of the `docs` folder: `.nojekyll`, `app.js`, `index.html`, `style.css`]_ | Confirmed the folder layout was correct and gave the steps to publish `/docs` with GitHub Pages | |


| 17 | "generate a README.md file for this project" | A full `README.md` with the problem, justification, complexity table, edge cases, structure, build steps and a real sample run | |
| 18 | "create a file with .md extension and write all the prompts of this chat in the file" | This file | |

## Things the team verified itself

- [ ] Traced insert, search and delete on paper for a collision case
- [ ] Traced the rehash (nodes are relinked into the new bucket array, not copied)
- [ ] Tested an empty table, a duplicate ID, a not-found ID and invalid input
- [ ] Understood the djb2 hash function and why the rehash threshold is 0.75
- [ ] Each member read and can explain all four modules, not only their own
