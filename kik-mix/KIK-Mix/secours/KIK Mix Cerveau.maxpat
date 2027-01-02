{
 "patcher": {
  "fileversion": 1,
  "appversion": {
   "major": 8,
   "minor": 6,
   "revision": 0,
   "architecture": "x64",
   "modernui": 1
  },
  "classnamespace": "box",
  "rect": [
   60.0,
   90.0,
   1300.0,
   800.0
  ],
  "openinpresentation": 1,
  "default_fontsize": 10.0,
  "default_fontface": 0,
  "default_fontname": "Arial",
  "gridonopen": 1,
  "gridsize": [
   8.0,
   8.0
  ],
  "gridsnaponopen": 1,
  "objectsnaponopen": 1,
  "statusbarvisible": 2,
  "toolbarvisible": 1,
  "devicewidth": 700.0,
  "boxes": [
   {
    "box": {
     "id": "obj-1",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      20.0,
      20.0,
      49.0,
      22.0
     ],
     "text": "plugin~",
     "outlettype": [
      "signal",
      "signal"
     ]
    }
   },
   {
    "box": {
     "id": "obj-2",
     "maxclass": "newobj",
     "numinlets": 2,
     "numoutlets": 2,
     "patching_rect": [
      20.0,
      60.0,
      56.0,
      22.0
     ],
     "text": "plugout~",
     "outlettype": [
      "signal",
      "signal"
     ]
    }
   },
   {
    "box": {
     "id": "obj-3",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      300.0,
      300.0,
      190.0,
      22.0
     ],
     "text": "js kikmix_cerveau.js",
     "outlettype": [
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-4",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 5,
     "patching_rect": [
      300.0,
      340.0,
      301.0,
      22.0
     ],
     "text": "route status btn_ecoute btn_avant askparams",
     "outlettype": [
      "",
      "",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-5",
     "maxclass": "newobj",
     "numinlets": 0,
     "numoutlets": 1,
     "patching_rect": [
      300.0,
      200.0,
      77.0,
      22.0
     ],
     "text": "r kikmix_up",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-6",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      300.0,
      230.0,
      56.0,
      22.0
     ],
     "text": "deferlow",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-7",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 3,
     "patching_rect": [
      420.0,
      200.0,
      105.0,
      22.0
     ],
     "text": "live.thisdevice",
     "outlettype": [
      "bang",
      "int",
      "int"
     ]
    }
   },
   {
    "box": {
     "id": "obj-8",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      420.0,
      230.0,
      56.0,
      22.0
     ],
     "text": "deferlow",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-9",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      420.0,
      260.0,
      30.0,
      22.0
     ],
     "text": "init",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-10",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      0.0,
      150.0,
      20.0
     ],
     "text": "KIK MIX   Cerveau",
     "fontsize": 12.0,
     "fontname": "Ableton Sans Bold",
     "presentation": 1,
     "presentation_rect": [
      8.0,
      6.0,
      160.0,
      18.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-11",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      20.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Ecouter",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Ecouter",
       "parameter_shortname": "Ecouter",
       "parameter_modmode": 0,
       "parameter_type": 2,
       "parameter_mmax": 1,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ]
      }
     },
     "mode": 1,
     "text": "1. Écouter",
     "texton": "J'écoute...",
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      8.0,
      32.0,
      112.0,
      24.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-12",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      80.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Mixer",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Mixer",
       "parameter_shortname": "Mixer",
       "parameter_modmode": 0,
       "parameter_type": 2,
       "parameter_mmax": 1,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ]
      }
     },
     "mode": 0,
     "text": "2. Mixer",
     "texton": "2. Mixer",
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      8.0,
      62.0,
      112.0,
      24.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-13",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      140.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Avant Apres",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Avant Apres",
       "parameter_shortname": "Avant Apres",
       "parameter_modmode": 0,
       "parameter_type": 2,
       "parameter_mmax": 1,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ]
      }
     },
     "mode": 1,
     "text": "Son : MIX KIK",
     "texton": "Son : ORIGINAL",
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      8.0,
      92.0,
      112.0,
      24.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-14",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      260.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Meme volume",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Meme volume",
       "parameter_shortname": "Meme volume",
       "parameter_modmode": 0,
       "parameter_type": 2,
       "parameter_mmax": 1,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ]
      }
     },
     "mode": 1,
     "text": "Même volume : non",
     "texton": "Même volume : oui",
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      8.0,
      119.0,
      112.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-15",
     "maxclass": "live.text",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      200.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Faders a zero",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Faders a zero",
       "parameter_shortname": "Faders a zero",
       "parameter_modmode": 0,
       "parameter_type": 2,
       "parameter_mmax": 1,
       "parameter_enum": [
        "off",
        "on"
       ],
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ]
      }
     },
     "mode": 0,
     "text": "Faders à 0 dB",
     "texton": "Faders à 0 dB",
     "outlettype": [
      "",
      ""
     ],
     "presentation": 1,
     "presentation_rect": [
      8.0,
      143.0,
      112.0,
      18.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-16",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      20.0,
      520.0,
      56.0,
      22.0
     ],
     "text": "deferlow",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-17",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      20.0,
      480.0,
      105.0,
      22.0
     ],
     "text": "prepend ecouter",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-18",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      120.0,
      480.0,
      35.0,
      22.0
     ],
     "text": "mixer",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-19",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      220.0,
      480.0,
      112.0,
      22.0
     ],
     "text": "prepend original",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-20",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      320.0,
      480.0,
      126.0,
      22.0
     ],
     "text": "prepend memevolume",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-21",
     "maxclass": "message",
     "numinlets": 2,
     "numoutlets": 1,
     "patching_rect": [
      420.0,
      480.0,
      42.0,
      22.0
     ],
     "text": "faders",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-22",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      500.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Intensite",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Intensite",
       "parameter_shortname": "Intensité",
       "parameter_modmode": 0,
       "parameter_type": 0,
       "parameter_unitstyle": 5,
       "parameter_mmin": 0.0,
       "parameter_mmax": 100.0,
       "parameter_initial_enable": 1,
       "parameter_initial": [
        60
       ],
       "parameter_exponent": 1.0
      }
     },
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      134.0,
      30.0,
      56.0,
      48.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-23",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      500.0,
      480.0,
      161.0,
      22.0
     ],
     "text": "prepend param intensite",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-24",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      560.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Kick et basse",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Kick et basse",
       "parameter_shortname": "Kick+basse",
       "parameter_modmode": 0,
       "parameter_type": 0,
       "parameter_unitstyle": 4,
       "parameter_mmin": -9.0,
       "parameter_mmax": 9.0,
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ],
       "parameter_exponent": 1.0
      }
     },
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      194.0,
      30.0,
      56.0,
      48.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-25",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      620.0,
      480.0,
      140.0,
      22.0
     ],
     "text": "prepend param rythme",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-26",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      620.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Synthes",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Synthes",
       "parameter_shortname": "Synthés",
       "parameter_modmode": 0,
       "parameter_type": 0,
       "parameter_unitstyle": 4,
       "parameter_mmin": -9.0,
       "parameter_mmax": 9.0,
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ],
       "parameter_exponent": 1.0
      }
     },
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      134.0,
      98.0,
      56.0,
      48.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-27",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      740.0,
      480.0,
      147.0,
      22.0
     ],
     "text": "prepend param synthes",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-28",
     "maxclass": "live.dial",
     "numinlets": 1,
     "numoutlets": 2,
     "patching_rect": [
      680.0,
      400.0,
      44.0,
      48.0
     ],
     "parameter_enable": 1,
     "varname": "Voix",
     "saved_attribute_attributes": {
      "valueof": {
       "parameter_longname": "Voix",
       "parameter_shortname": "Voix",
       "parameter_modmode": 0,
       "parameter_type": 0,
       "parameter_unitstyle": 4,
       "parameter_mmin": -9.0,
       "parameter_mmax": 9.0,
       "parameter_initial_enable": 1,
       "parameter_initial": [
        0
       ],
       "parameter_exponent": 1.0
      }
     },
     "outlettype": [
      "",
      "float"
     ],
     "presentation": 1,
     "presentation_rect": [
      194.0,
      98.0,
      56.0,
      48.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-29",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      860.0,
      480.0,
      126.0,
      22.0
     ],
     "text": "prepend param voix",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-30",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      0.0,
      150.0,
      20.0
     ],
     "text": "...",
     "fontsize": 11.0,
     "fontname": "Ableton Sans Bold",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      6.0,
      430.0,
      18.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-31",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 1,
     "patching_rect": [
      300.0,
      380.0,
      77.0,
      22.0
     ],
     "text": "prepend set",
     "outlettype": [
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-32",
     "maxclass": "newobj",
     "numinlets": 1,
     "numoutlets": 10,
     "patching_rect": [
      480.0,
      340.0,
      161.0,
      22.0
     ],
     "text": "route 0 1 2 3 4 5 6 7 8",
     "outlettype": [
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      "",
      ""
     ]
    }
   },
   {
    "box": {
     "id": "obj-33",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      40.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      28.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-34",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      65.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      43.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-35",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      90.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      58.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-36",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      115.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      73.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-37",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      140.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      88.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-38",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      165.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      103.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-39",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      190.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      118.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-40",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      215.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      133.0,
      430.0,
      17.0
     ]
    }
   },
   {
    "box": {
     "id": "obj-41",
     "maxclass": "comment",
     "numinlets": 1,
     "numoutlets": 0,
     "patching_rect": [
      900.0,
      240.0,
      150.0,
      20.0
     ],
     "text": "",
     "fontsize": 9.5,
     "fontname": "Ableton Sans Medium",
     "presentation": 1,
     "presentation_rect": [
      260.0,
      148.0,
      430.0,
      17.0
     ]
    }
   }
  ],
  "lines": [
   {
    "patchline": {
     "source": [
      "obj-1",
      0
     ],
     "destination": [
      "obj-2",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-1",
      1
     ],
     "destination": [
      "obj-2",
      1
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-3",
      0
     ],
     "destination": [
      "obj-4",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-5",
      0
     ],
     "destination": [
      "obj-6",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-6",
      0
     ],
     "destination": [
      "obj-3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-7",
      0
     ],
     "destination": [
      "obj-8",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-8",
      0
     ],
     "destination": [
      "obj-9",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-9",
      0
     ],
     "destination": [
      "obj-3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-16",
      0
     ],
     "destination": [
      "obj-3",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-11",
      0
     ],
     "destination": [
      "obj-17",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-17",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-12",
      0
     ],
     "destination": [
      "obj-18",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-18",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-13",
      0
     ],
     "destination": [
      "obj-19",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-19",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-14",
      0
     ],
     "destination": [
      "obj-20",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-20",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-15",
      0
     ],
     "destination": [
      "obj-21",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-21",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      1
     ],
     "destination": [
      "obj-11",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      2
     ],
     "destination": [
      "obj-13",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      3
     ],
     "destination": [
      "obj-14",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-22",
      0
     ],
     "destination": [
      "obj-23",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-23",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      3
     ],
     "destination": [
      "obj-22",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-24",
      0
     ],
     "destination": [
      "obj-25",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-25",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      3
     ],
     "destination": [
      "obj-24",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-26",
      0
     ],
     "destination": [
      "obj-27",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-27",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      3
     ],
     "destination": [
      "obj-26",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-28",
      0
     ],
     "destination": [
      "obj-29",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-29",
      0
     ],
     "destination": [
      "obj-16",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      3
     ],
     "destination": [
      "obj-28",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-4",
      0
     ],
     "destination": [
      "obj-31",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-31",
      0
     ],
     "destination": [
      "obj-30",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-3",
      1
     ],
     "destination": [
      "obj-32",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      0
     ],
     "destination": [
      "obj-33",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      1
     ],
     "destination": [
      "obj-34",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      2
     ],
     "destination": [
      "obj-35",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      3
     ],
     "destination": [
      "obj-36",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      4
     ],
     "destination": [
      "obj-37",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      5
     ],
     "destination": [
      "obj-38",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      6
     ],
     "destination": [
      "obj-39",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      7
     ],
     "destination": [
      "obj-40",
      0
     ]
    }
   },
   {
    "patchline": {
     "source": [
      "obj-32",
      8
     ],
     "destination": [
      "obj-41",
      0
     ]
    }
   }
  ],
  "parameters": {
   "obj-11": [
    "Ecouter",
    "Ecouter",
    0
   ],
   "obj-12": [
    "Mixer",
    "Mixer",
    0
   ],
   "obj-13": [
    "Avant Apres",
    "Avant Apres",
    0
   ],
   "obj-14": [
    "Meme volume",
    "Meme volume",
    0
   ],
   "obj-15": [
    "Faders a zero",
    "Faders a zero",
    0
   ],
   "obj-22": [
    "Intensite",
    "Intensité",
    0
   ],
   "obj-24": [
    "Kick et basse",
    "Kick+basse",
    0
   ],
   "obj-26": [
    "Synthes",
    "Synthés",
    0
   ],
   "obj-28": [
    "Voix",
    "Voix",
    0
   ],
   "parameterbanks": {}
  },
  "dependency_cache": [],
  "autosave": 0
 }
}