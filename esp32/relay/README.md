# Optional Dugerior relay

The board opens a WebSocket to a Worker and the bridge exchanges encrypted messages through the same Worker. Use local access first. The relay ID controls routing and is separate from the 32-byte Noise key. The board sends the ID over plain HTTP. Anyone observing that path can see the ID. Keep the Noise key on the board and the trusted bridge only.

1. In this directory, sign in with `npx --yes wrangler@4 login`. Review `wrangler.toml` and run `./deploy.sh` to publish to your account. This creates a private `bridge/aktarma.kimlik` in the project and sets the Worker secret `KIMLIKLER`.
2. On the board, put one line of the form `HOST 80 ID` in `/notlar/aktarma.txt`. Use the bare hostname of the deployment and your generated ID. The board expects the WebSocket upgrade at `/kart/ID` without a redirect.
3. Put the HTTPS base URL ending in `/k/ID` in `bridge/adres.txt`. The bridge appends a session ID. Keep relay identifiers out of shared notes, chat and logs. Removing the board file and rebooting disables outbound relay use.

The client POST route is `/k/ID/SESSION`. DELETE releases the session. Only the relay implementation depends on Cloudflare Workers and Durable Objects.
