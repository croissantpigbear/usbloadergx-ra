#! /bin/bash

# Semantic versioning would be better, but for now we'll continue to use the revision
rev_new=$(cat version.txt)
# [RA] The version of the RetroAchievements build, for the loading screen and
# the Homebrew Channel. RA_VER, and the texts of meta.xml below, are ours.
ra_new=$(cat version-ra.txt)
ra_old=$(sed -n 4p ./source/version.h 2>/dev/null | cut -d '"' -f 2)
rev_old=$(sed -n 2p ./source/version.h 2>/dev/null | cut -d '"' -f 2)

# Retrieve git info
git_new=$(git rev-parse HEAD 2>/dev/null | head -c 7)
[ -z "$git_new" ] && git_new="0000001"
commit_message=$(git show -s --format="%<(52,trunc)%s" HEAD 2>/dev/null | xargs echo -n)
[ -z "$commit_message" ] && commit_message="unable to get the commit message"
git_old=$(sed -n 3p ./source/version.h 2>/dev/null | cut -d '"' -f 2)

if [ "$rev_new" != "$rev_old" ] || [ "$git_new" != "$git_old" ] || [ "$ra_new" != "$ra_old" ]; then
	rm -f ./source/version.h 2>/dev/null
	echo "// Don't manually edit this file" >> ./source/version.h
	echo "#define LOADER_REV \"$rev_new\"" >> ./source/version.h
	echo "#define GIT_VER \"$git_new\"" >> ./source/version.h
	echo "#define RA_VER \"$ra_new\"" >> ./source/version.h
fi

if [ "$git_new" != "$git_old" ]; then
	if [ -z "$git_old" ]; then
		echo "Created version.h and set the commit ID to $git_new ($commit_message)" >&2
	else
		echo "Changed the commit ID from $git_old to $git_new ($commit_message)" >&2
	fi
	
	echo >&2
fi

# The HBC requires this date format for app sorting
rev_date=`date -u +%Y%m%d%H%M%S`
cat <<EOF > ./HBC/meta.xml
<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<app version="1">
	<name> USB Loader GX RA</name>
	<coder>blackb0x; RetroAchievements: croissantpigbear</coder>
	<version>4.0 r$rev_new-$ra_new</version>
	<release_date>$rev_date</release_date>
	<!-- to enable arguments change disabled_arguments to arguments -->
	<disabled_arguments>
		<arg>--ios=249</arg>
		<arg>--bootios=58</arg>
		<arg>--usbport=0</arg>
		<arg>--sdmode=0</arg>
	</disabled_arguments>
	<ahb_access/>
	<short_description>USB Loader GX with RetroAchievements</short_description>
	<long_description>An unofficial build of USB Loader GX with RetroAchievements for your Wii games, through xeRAbora (with Wii support) on a PC on the same network. Set it up in Settings, RetroAchievements.

USB Loader GX allows you to install your games to a USB storage device or SD card. You can then boot your games faster, download and use cheats, or apply various patches.

RetroAchievements:
https://github.com/croissantpigbear/xerabora
USB Loader GX:
https://github.com/wiidev/usbloadergx
Support:
https://gbatemp.net/threads/149922</long_description>
</app>
EOF
