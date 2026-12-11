# Stack-chan / xiaozhi (optional)

The board doesn't talk to the robot or to the language model directly: a
Stack-chan (or any other xiaozhi device) runs on the xiaozhi voice service,
and xiaozhi gives each agent an MCP endpoint that outside tools can join. Copy
it from the MCP page of the assistant's app (it looks like
`wss://api.xiaozhi.me/mcp/?token=...`) into **Stack-chan voice control** on the
Wi-Fi page. Which model the agent uses (Qwen, DeepSeek...) makes no difference.

With that endpoint saved and USB power, the board stays online as an
MCP server. A xiaozhi agent (for example on a Stack-chan) can then check the
pet's status and feed it, play with it, bathe it, put it to bed or wake it,
give candy or medicine, report chess points and Pokédex progress, buy cheap
items and list the farm.
