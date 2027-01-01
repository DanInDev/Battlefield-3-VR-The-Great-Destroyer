# Host for friends

Set your server up first: [Play solo](SETUP.md#play-solo).

1. Press **Copy invite** on the launcher's **Host** page and send it in a private message: your server's password is inside.
2. If they aren't on your home network, forward **UDP 7948** and **UDP 25200** on your router to your PC.

Everyone needs the same version of the mod. Friends without VR can join too, and see your head, hands and gun move. Press **Stop** when you're done.

> [!NOTE]
> Two people in VR at the same time hasn't been tested yet. If you try it, please
> [tell us how it went](https://github.com/DanInDev/Battlefield-3-VR-The-Great-Destroyer/issues).

## Change the game

Everything is on the launcher's **Host** page, and it remembers your choices:

| Button | What it does |
| --- | --- |
| **Map** and **mode** | The next round's. Only maps you have installed and the bots can play are listed |
| **Tickets** | How long a round lasts, from 25% to 400% of the game's own. From the next round |
| **Number of bots** | 0 to 120. Up to 24 are all your enemies; with more, both teams get bots. Above 64 the server starts to lag, even on a fast PC. If you go higher while playing, press **New round** to get them all |
| **Bots** | How good they are: peaceful (they never attack you), easy, medium, hard, extreme. At once |
| **New round** | Ends the round for everyone and starts the next, with what you picked |

Health, recoil and suppression are under **Game rules** on the Host page. Keep the Host tab open for those to reach the server.

**Game password** (on the Host page) is on from the start: **Set up server** makes a random one, so the empty box means "unchanged", not "none". Type your own (12 to 32 letters and digits) and press
**Set**, or press **New random one**. Old invite links then stop working, so send your friends a new one. The password is never shown.
You can tick it off, but then anyone who finds your server can join. BF3 VR Multiplayer is in early development and has no security
guarantees yet, so we recommend leaving it on.

**Advanced** (a button on the Host page) has the settings most people never need:

| Setting | Good to know |
| --- | --- |
| **Server folder** | Where the server's files are, if you moved them or have more than one server. Stop the server first |
| **Ports** | Change them if something else uses them. Stop the server first. Friends outside your home need both UDP ports forwarded; never forward the admin port |

## More

How it all works, every server command and the test bench: [TOGETHER.md](TOGETHER.md). A server on a separate machine:
[MULTIPLAYER.md](MULTIPLAYER.md#a-dedicated-server-machine-m1).
