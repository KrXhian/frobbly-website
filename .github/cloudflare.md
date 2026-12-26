# How the site remembers the moon and little Frobbly

The site has no JavaScript, and GitHub Pages can't set cookies. Cloudflare sits in front of it and does the remembering, with rules only and no code.

1. Pressing a button is a plain HTML and CSS switch. The page changes right away.
2. That CSS also loads an empty picture from `choice/`, a new address for every press.
3. Cloudflare sends a cookie along with that picture.
4. On the next page, Cloudflare sees the cookie and sends `night-flipped.css` in place of `night.css`, or `motion-flipped.css` in place of `motion.css`. GitHub makes those two files in `workflows/site.yml`.

"Flipped" means the opposite of what the visitor's device asks for. Pressing the button again deletes the cookie. Without the rules everything still works, but the choice is forgotten on the next page.

## The rules

They live in the Cloudflare dashboard, under Rules. The first two kinds are Transform Rules, and the free plan allows 10 of those.

### URL Rewrite Rules

| When | Rewrite the path to |
| --- | --- |
| `(http.request.uri.path eq "/choice/night.css" and http.cookie contains "night=flipped")` | `/choice/night-flipped.css` |
| `(http.request.uri.path eq "/choice/motion.css" and http.cookie contains "motion=flipped")` | `/choice/motion-flipped.css` |

### Response Header Transform Rules

| When | Do | Header | Value |
| --- | --- | --- | --- |
| `(http.request.uri.path eq "/choice/night-flipped.svg")` | Add static | `set-cookie` | `night=flipped; Path=/; Max-Age=31536000; Secure; SameSite=Lax` |
| `(http.request.uri.path eq "/choice/night-normal.svg")` | Add static | `set-cookie` | `night=; Path=/; Max-Age=0; Secure; SameSite=Lax` |
| `(http.request.uri.path eq "/choice/motion-flipped.svg")` | Add static | `set-cookie` | `motion=flipped; Path=/; Max-Age=31536000; Secure; SameSite=Lax` |
| `(http.request.uri.path eq "/choice/motion-normal.svg")` | Add static | `set-cookie` | `motion=; Path=/; Max-Age=0; Secure; SameSite=Lax` |
| `(starts_with(http.request.uri.path, "/choice/"))` | Set static | `cache-control` | `no-store` |

### Cache Rules

| When | Do |
| --- | --- |
| All incoming requests | Bypass cache |

This one is only so a push shows up right away. Without it, Cloudflare keeps old copies of the styles and pictures for about 10 minutes.

## The settings

- DNS: the `A` records and `www` are proxied (orange cloud).
- SSL/TLS: Full.
- Caching: Browser Cache TTL is "Respect Existing Headers".
- Anything that adds scripts to pages stays off: Web Analytics, Email Address Obfuscation, Rocket Loader and Bot Fight Mode.
