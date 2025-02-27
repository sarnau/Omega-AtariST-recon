00	1	0	0	0	Resume
01	40	1	2	1	Move Tank Forward #
02	40	1	2	1	Move Tank Backward #
03	40	2	2	0	Fire Weapon At Closest Object
04	1	0	0	0	Self Destruct
05	16	0	1	1	Turn Tank Left #
06	16	0	1	1	Turn Tank Right #
07	16	0	1	1	Turn Tank To #
08	16	0	1	2	Turn Tank To # #
09	1	0	0	2	If Not Being Scanned Then !
0A	4	0	1	1	Detect Obstruction At #
0B	16	0	1	0	Turn Tank To Face Enemy Hq
0C	16	0	1	0	Turn Tank To Face Enemy Tank
0D	8	0	1	0	Scan For Enemy Hq
0E	1	0	0	2	If Treads Functional Then !
0F	1	0	0	2	If Treads Not Functional Then !
10	1	0	0	2	If Fuel Remaining Then !
11	1	0	0	2	If Fuel Empty Then !
12	1	0	0	2	If Shield Up Then !
13	1	0	0	2	If Shield Down Then !
14	8	0	1	0	Scan For Closest Object
15	16	0	1	1	Rotate Scanner Left #
16	16	0	1	1	Rotate Scanner Right #
17	16	0	1	1	Rotate Scanner To #
18	5	0	0	0	Lock Scanner
19	5	0	0	0	Unlock Scanner
1A	1	0	0	2	If Scanner Is Locked Then !
1B	1	0	0	2	If Scanner Is Unlocked Then !
1C	1	0	0	2	If Scanner Functional Then !
1D	1	0	0	2	If Scanner Not Functional Then !
1E	40	2	2	0	Fire Weapon At Enemy Tank
1F	1	0	0	2	If Weapon Functional Then !
20	1	0	0	2	If Weapon Not Functional Then !
21	8	0	0	0	Jam
22	1	0	0	2	If Being Scanned Then !
23	15	0	0	0	Launch Remote Scanner
24	4	0	1	0	Detect Obstruction At Tank Direction
25	4	0	1	0	Detect Obstruction At Scanner Direction
26	16	0	1	0	Align Tank With Scanner
27	1	0	0	2	If Movement Is Obstructed Then !
28	1	0	0	2	If Movement Is Not Obstructed Then !
29	1	0	0	2	If Scanner Aligned Then !
2A	1	0	0	2	If Scanner Not Aligned Then !
2B	1	0	0	2	If Tank Is Facing Enemy Tank Then !
2C	1	0	0	2	If Tank Is Not Facing Enemy Tank Then !
2D	1	0	0	2	If Remote Available Then !
2E	1	0	0	2	If Remote Unavailable Then !
2F	1	0	0	2	If Tank Facing Enemy Hq Then !
30	1	0	0	2	If Tank Not Facing Enemy Hq Then !
31	1	0	0	2	Goto !
32	1	0	0	2	Gosub !
33	1	0	0	0	Return
34	1	0	0	2	# = #
35	40	2	2	2	Fire Weapon At # #
36	1	0	0	3	# = # + #
37	1	0	0	3	# = # - #
38	16	0	1	2	Rotate Scanner To # #
39	16	0	1	0	Rotate To Face Enemy Tank
3A	8	0	1	0	Scan For Enemy Tank
3B	1	0	0	2	If Enemy Tank Was Found Then !
3C	1	0	0	2	If Enemy Tank Was Not Found Then !
3D	1	0	0	0	Switch Off
3E	1	0	0	0	Copy Data
3F	1	0	0	2	If Object Found Then !
40	1	0	0	5	If # ? # Then !
41	1	0	0	2	If Enemy Hq Was Found Then !
42	1	0	0	6	If # ? # + # Then !
43	1	0	0	6	If # ? # - # Then !
44	1	0	0	2	If Enemy Hq Was Not Found Then !
45	1	0	0	4	If Tank Is Facing # # Then !
46	1	0	0	2	If Object Not Found Then !
47	1	0	0	2	If Enemy Tank Is Within Range Then !
48	1	0	0	2	If Enemy Tank Beyond Range Then !
49	1	0	0	2	If Object Is Within Range Then !
4A	1	0	0	2	If Object Is Beyond Range Then !
4B	1	0	0	2	If Repair Kit Is Available Then !
4C	1	0	0	2	If Repair Kit Is Unavailable Then !
4D	10	0	0	0	Raise
4E	5	0	0	0	Lower
4F	1	0	0	4	If Tank Is Not Facing # # then !
50	16	0	1	0	Align Scanner
51	60	0	0	0	Repair Internal
52	60	0	0	0	Repair Armor
53	60	0	0	0	Repair Treads
54	60	0	0	0	Repair Scanner
55	60	0	0	0	Repair Weapon
56	1	0	0	1	Transmit Code # To Team
57	1	0	0	0	Switch On
58	1	0	0	0	Clear Data
59	1	0	0	2	Get Distance To # #
5A	40	2	2	0	Fire Weapon At Tank Direction
5B	40	2	2	0	Fire Weapon At Scanner Direction
5C	40	2	2	0	Fire Weapon At Obstruction
5D	1	0	0	2	If Last Key Pressed Then !
5E	1	0	0	3	If Key = % Then !
5F	1	0	0	2	If Object is Enemy Hq then !
60	1	0	0	2	If Object is Ally Hq then !
61	1	0	0	2	If Obstruction Is Enemy Hq Then !
62	1	0	0	2	If Obstruction Is Ally Hq Then !
63	40	2	2	0	Fire Weapon At Enemy Hq
64	1	0	0	2	If Enemy Hq Is Within Range Then !
65	1	0	0	2	If Enemy Hq Is Beyond Range Then !
66	1	0	0	3	If Ally Tank # Is Active Then !
67	1	0	0	3	If Ally Tank # Is Inactive Then !
68	1	0	0	0	Get Random
69	1	0	0	1	Get Random To #
6A	1	0	0	0	Beep
6B	1	0	0	0	Break
