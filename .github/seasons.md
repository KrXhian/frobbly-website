# When the pond changes

The pond on frobbly.org dresses up for the season by itself. `seasons/seasons.c` checks the date in the Philippines and puts the right drawings into every page.

## The dates

| Season | From | To | What you see |
| --- | --- | --- | --- |
| New Year | December 27 | January 2 | Party hats, confetti, the year in gold, and fireworks on the water at night |
| Valentine's | February 8 | February 14 | Heart lily pads, pink flowers, a white duck, and a pink frog beside Frobbly |
| Lent | Ash Wednesday | The day before Easter | Palm leaves, purple flowers, one candle, and calmer water |
| Frobbly's birthday | March 22 | March 22 | A sign, party hats, a cake with candles, balloons and confetti |
| Summer | Easter Sunday | May 31 | Sunglasses, a floatie for the duck, a beach ball, halo-halo and brighter water |
| KrXhian's birthday | April 20 | April 20 | A party on the profile page, and a sign on Home |
| Halloween | October 15 | October 31 | A witch hat, carved pumpkins that glow at night, and a duck that says Boo |
| Christmas | December 1 | December 26 | Santa hats, presents, poinsettias, and lights along the grass |

On every other day, the pond looks the way it always does.

If two seasons land on the same day, the two birthdays win first, then Valentine's. That is why Lent waits until February 15 in some years.

## Easter moves

The program works out Easter by itself, so nobody has to update these:

| Year | Ash Wednesday | Easter Sunday |
| --- | --- | --- |
| 2027 | February 10 | March 28 |
| 2028 | March 1 | April 16 |
| 2029 | February 14 | April 1 |
| 2030 | March 6 | April 21 |

## When it really changes

GitHub builds the site every night. `workflows/site.yml` asks for 12:07 AM in the Philippines, but GitHub often starts late, so a new season usually shows up in the morning. A push changes it right away, and so does the "Run workflow" button on the Actions tab.

GitHub stops the nightly builds after 60 days without a push. The same tab has a button that starts them again.

## Changing a season

- **Its dates:** edit the list near the top of `seasons/seasons.c`. That list decides, so please update the table here too.
- **Its drawings:** edit its file in `seasons/`, like `seasons/birthday.html`.
- **A new season:** copy one of those files, change it, and add it to the list. The first one that fits the day wins, so put short seasons above long ones.
