# little guys: the website

The page for *Little Guys*, a game by t. griffiths. Plain HTML, CSS and JavaScript. Nothing to install, nothing to build. Every path is relative, so it works at any address.

## Look at it on your own computer

In a terminal, in this folder:

```
python -m http.server 8124
```

Then open http://localhost:8124. Opening `index.html` by double-click mostly works, but the sounds and the certificate need the line above.

## Put it on GitHub Pages

The contents of this folder are the whole repository: `index.html` sits at the top, not inside a `website` folder.

1. On the new repository's page press **uploading an existing file**. Drag in everything that is inside this folder, including `.nojekyll`. Wait until every file is listed, then press **Commit changes**.
2. Open **Settings**, then **Pages**. Under **Build and deployment** set **Source** to **Deploy from a branch**, **Branch** to `main` and the folder to `/ (root)`. Press **Save**.
3. Wait a minute or two, then open https://theymightbe.github.io/little-guys/

To change something later, upload the changed files the same way. They replace the old ones.

## Addresses

| What | Where |
|---|---|
| The site's own address, for link previews | `og:url` and `og:image` in `index.html`. Only if the site moves |
| `GITHUB_URL` | top of `js/site.js`. The github link in the menu. Empty hides it |
| `PLAY_URL` | top of `js/site.js`. Empty until there is a working build people may play. The big "play little guys" buttons then appear by themselves |

## What is where

```
index.html        the page
404.html          the egg you get at a wrong address
css/site.css      how it looks
js/site.js        what it does, and everything he says
js/data.js        where each sound begins, and when he opens his mouth in the song
fonts/            the game's own letters as a web font
img/              sprites, wallpaper, buttons, icons, share picture
img/clips/        moving recordings of the game, each with a still one
img/screens/      screenshots
audio/            one song and the short sounds, from the game's synthesizer
ASSETS.md         where every picture and sound came from
```