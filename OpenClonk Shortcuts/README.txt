Rebuild OpenClonk Local updates the Windows engine used by the desktop game
shortcuts. Close the installed game before running it. Changed files are
backed up next to the installation.

Rebuild OpenClonk Web builds and stages a Web release locally.
Upload Latest Web Build publishes that staged release to tonky.cc.
Upload All Slime World Scenarios repacks the current SlimeWorld*.ocs folders
and publishes them with the last staged engine. It does not recompile the engine.

Uploads use the OpenClonk deployment script and its existing SSH settings.
Local games and editors use the sibling openclonk checkout, openclonk.exe
and unpacked planet data. Games share %APPDATA%\OpenClonk, Development.ini,
Dev Player 1 (WASD) and Dev Player 2 (keypad). Older profiles remain intact.

Slime Race has one- and two-player shortcuts for Easy, Medium and Hard.
The original shortcuts start Easy. In Hard, hold Up when landing on a slime
pad to bounce over the steep hills.
Sky Climb and Ridge Run need a web release containing their maps before
their online links can launch them.

Update OpenClonk from Git fetches master from openclonk/openclonk and
fast-forwards the local master. A checked-out feature branch stays in place.
