---
title: Why Our Blog Runs on C
date: 2026-12-28
---

This post started as a Markdown note. A small program written in C turned it into the page you are reading.

We write our posts in [Skillweaver](https://skillweaver.ai), a very beautiful Markdown editor we made. We recommend giving it a try!

![This post open in Skillweaver, with the list of notes on the left and a small frog on a lily pad](../../images/skillweaver.webp)

Most blogs use a ready-made generator in JavaScript, Python, Ruby or Go. Those are good tools, and any of them would have been the sensible choice. We wrote ours in C anyway.

## We tried Python first

Our first blog builder was in Python. It did the job, but for us it seemed to be lacking something. And honestly, we were sick and tired of Python. So we started over in C.

## We didn't want to look after a pile of packages

Our program uses the C standard library and nothing else. There is no package list to update, and no plugin that stops working one morning because someone changed something upstream.

It is about 1,950 lines, split into 14 small files with plain names: `posts.c` reads a note, `tables.c` makes tables, `links.c` makes links. If something looks wrong on the blog, we know which file to open.

## C stays put

C has been around since the early 1970s, and C from decades ago often still compiles today. We [chose plain HTML](why-frobbly.md) for this website for the same reason. We would like to come back in ten years, run the same program, and get the same blog.

## The compile step was the problem

What we don't like about compiled languages is the extra step: change a line, build, run, repeat. For a small blog, that gets old fast.

Then we found [TCC](https://bellard.org/tcc/), the Tiny C Compiler, first written by Fabrice Bellard. It compiles C and runs it right away, so C behaves like a script:

```
tcc .github/blog/*.c -run @ blogs/posts/*.md
```

That one line builds the whole blog. GitHub runs it every time we push, and it compiles and finishes in under a second. Installing TCC takes longer than using it.

## How it actually works

```mermaid
flowchart TD
  A[We write a note in Skillweaver] --> B[We push it to GitHub]
  B --> C[The blog program turns the note into a page]
  C --> D[The season program dresses the pond]
  D --> E[GitHub publishes the website]
  E --> F[You read it on frobbly.org]
```

In our note, that flow is a [Mermaid](https://mermaid.js.org) diagram, which normally needs JavaScript to show up on a website. We don't have any, so we taught our C program to draw simple ones as plain HTML.

## It's not all fun

C gives you very little for free. Text doesn't grow by itself, so we wrote that part. There is no Markdown reader included, so we wrote that too.

We also cheat a little. Our program never gives memory back while it runs. It lives for a moment, and the computer cleans up when it exits. Please don't do this in a program that has to stay open all day.

## Now it dresses the pond too

A second C program checks the date and changes the pond for the season. That is why Frobbly wears a party hat around New Year.

It has already saved us once. A friend opened this website on an iPad with an older Safari, and the party hats, the flowers and the confetti were all solid black. That Safari didn't understand the way we mix colors. We taught the C program to write those colors in an older way, and every season was fixed at once.

## No JavaScript, on purpose

This website has no JavaScript because we wanted to challenge ourselves. How far can we go with animations if we never touch it? Frobbly blinks, the fish swim and the water moves, all with HTML and CSS.

It's fun, and it's annoying at the same time. The links were the worst part.

You can press the moon for night mode, and press little Frobbly to play or stop the animations. The next page has to remember both. On our first try, we kept your choice in the page address, so we had to write every link four times, once for each mix of the two buttons. Then someone pressed Back, and the website forgot the choice anyway.

So we let Cloudflare do the remembering:

1. You press the moon, and CSS turns the page dark right away.
2. That same CSS loads a tiny empty picture.
3. Cloudflare sends a cookie along with the picture.
4. When you open the next page, Cloudflare sees the cookie and sends the night styles.

Now our links are plain links again, Back works, and there is still no JavaScript. If you want to copy the idea, [our rules are on GitHub](https://github.com/KrXhian/frobbly-website/blob/main/.github/cloudflare.md).

## Zooming, also without JavaScript

Click a picture in this post, like the Skillweaver one near the top. It opens big, and on a computer with Chrome, Edge or Brave, your mouse wheel zooms in toward the spot you are pointing at. Move the mouse, and the picture moves with it.

We first thought this part was impossible without JavaScript. It isn't. It's just sneaky:

1. The C program writes a big hidden copy of each picture into the page. The browser itself knows how to open and close it.
2. Behind the big picture is a tall, invisible page. Your wheel is really scrolling that page, and CSS turns the scrolling into zoom.
3. CSS can't ask where your mouse is, but it knows when the mouse is over something. So the C program lays 144 invisible boxes over the picture, 16 across and 9 down, and CSS zooms toward the box you are on.

On phones, and in Firefox and Safari, you get plus and minus buttons, then swipe or scroll to look around. On an older Safari, the picture simply opens on its own page.

The one thing we still can't do is let you grab the picture and drag it with the mouse. That really does need JavaScript.

## Should you do this?

Probably not, if you just want to start writing. Pick a ready-made tool and go.

But if you want to understand every part of your own website, try building one small piece yourself. Ours is [open on GitHub](https://github.com/KrXhian/frobbly-website), so feel free to read it, borrow from it, or tell us what we got wrong.


