/* JSRF Decompilation: JSRF/data_00227AD0.cpp
Data only: the texts of the graffiti menu in each language (the entries of the menu, the lines and hints of its
pages, the help of the keyboard, the captions of the tag sizes), read by the menu, its pages, the tag board and
the editor (GraffitiMenuPictures to GraffitiTagSave). Their strings lie in the image behind all of CGraffitiTagSelect's
constants (its vtable, 48.0f, 78.0f, 2.6f), where only another object's data can lie, and the tables follow
that object's own in .data.
*/

#include <xtl.h>

// Address: 0x00227AD0
char * graffitiMenu_ja[3] = {
	"\203Q\201[\203\200\202\305\216g\202\244\203O\203\211\203t\203B\203e\203B\202\360\221I\202\324",
	"\201@\201@\201@\203O\203\211\203t\203B\203e\203B\202\360\215\354\202\351\201@\201@\201@",
	"\201@\201@ \203O\203\211\203t\203B\203e\203B\202\360\202\310\202\250\202\267 \201@\201@"
};

// Address: 0x00227ADC
char * graffitiMenu_en[3] = {
	"Pick graffiti to use.",
	"Create your own graffiti.",
	"Graffiti Edit"
};

// Address: 0x00227AE8
char * graffitiMenu_fr[3] = {
	"Choisis le graf \340 utiliser.",
	"Dessine ton graf perso",
	"Editer le graf"
};

// Address: 0x00227AF4
char * graffitiMenu_de[3] = {
	"Such dir 'n Graffiti aus.",
	"Entwirf dein eigenes Graffiti!",
	"Graffiti editieren"
};

// Address: 0x00227B00
char * graffitiMenu_es[3] = {
	"Escoge un graffiti.",
	"Crea tu propio graffiti.",
	"Editar Graffiti"
};

// Address: 0x00227B0C
char * graffitiMenu_it[3] = {
	"Scegli il graffito da usare.",
	"Crea il tuo graffito.",
	"Modifica graffito"
};

// Address: 0x00227B18
char ** graffitiMenuStrings[6] = {
	graffitiMenu_ja,
	graffitiMenu_en,
	graffitiMenu_fr,
	graffitiMenu_de,
	graffitiMenu_es,
	graffitiMenu_it
};

// Address: 0x00227B30
char * tagSizeHint_ja[1] = {
	"\203T\203C\203Y\202\360\221I\221\360\202\265\202\353"
};

// Address: 0x00227B34
char * tagSizeHint_en[1] = {
	"Pick a tag size, will ya?"
};

// Address: 0x00227B38
char * tagSizeHint_fr[1] = {
	"Choisis une taille de graf !"
};

// Address: 0x00227B3C
char * tagSizeHint_de[1] = {
	"Such dir 'ne Gr\366\337e aus."
};

// Address: 0x00227B40
char * tagSizeHint_es[1] = {
	"\277Qu\351 tama\361o quieres?"
};

// Address: 0x00227B44
char * tagSizeHint_it[1] = {
	"Quanto \350 grosso il graffito?"
};

// Address: 0x00227B48
char ** g_tagSizeHintTexts[6] = {
	tagSizeHint_ja,
	tagSizeHint_en,
	tagSizeHint_fr,
	tagSizeHint_de,
	tagSizeHint_es,
	tagSizeHint_it
};

// Address: 0x00227B60
char * okHint_ja[1] = {
	"\203P\203b\203e\203C"
};

// Address: 0x00227B64
char * okHint_en[1] = {
	"OK"
};

// Address: 0x00227B68
char * okHint_fr[1] = {
	"OK"
};

// Address: 0x00227B6C
char * okHint_de[1] = {
	"OK"
};

// Address: 0x00227B70
char * okHint_es[1] = {
	"OK"
};

// Address: 0x00227B74
char * okHint_it[1] = {
	"OK"
};

// Address: 0x00227B78
// Layout: stand-in (each table cast to the type it has)
char ** g_okHintTexts[6] = {
	(char * *)okHint_ja,
	(char * *)okHint_en,
	(char * *)okHint_fr,
	(char * *)okHint_de,
	(char * *)okHint_es,
	(char * *)okHint_it
};

// Address: 0x00227B90
char * g_backHintJapanese[1] = {
	"\203\202\203h\203\213"
};

// Address: 0x00227B94
char * g_backHintEnglish[1] = {
	"Back"
};

// Address: 0x00227B98
char * g_backHintFrench[1] = {
	"Arr."
};

// Address: 0x00227B9C
char * g_backHintGerman[1] = {
	"Zur."
};

// Address: 0x00227BA0
char * g_backHintSpanish[1] = {
	"Atr\341s"
};

// Address: 0x00227BA4
char * g_backHintItalian[1] = {
	"Ind."
};

// Address: 0x00227BA8
// Layout: stand-in (each table cast to the type it has)
char ** g_backHintTexts[6] = {
	(char * *)g_backHintJapanese,
	(char * *)g_backHintEnglish,
	(char * *)g_backHintFrench,
	(char * *)g_backHintGerman,
	(char * *)g_backHintSpanish,
	(char * *)g_backHintItalian
};

// Address: 0x00227BC0
char * g_tagBoardHintsJapanese[2] = {
	"\217C\220\263\202\267\202\351\212G\202\360\221I\221\360\202\265\202\353",
	"\202\261\202\352\202\305\202\242\202\242\202\251\201H"
};

// Address: 0x00227BC8
char * g_tagBoardHintsEnglish[2] = {
	"Pick a graffiti.",
	"Is this what ya want? "
};

// Address: 0x00227BD0
char * g_tagBoardHintsFrench[2] = {
	"Choisis un graf.",
	"Tu veux vraiment ?"
};

// Address: 0x00227BD8
char * g_tagBoardHintsGerman[2] = {
	"W\344hl ein Graffiti.",
	"Willste das?"
};

// Address: 0x00227BE0
char * g_tagBoardHintsSpanish[2] = {
	"Escoge un graffiti.",
	"\277Es \351ste el que quieres?"
};

// Address: 0x00227BE8
char * g_tagBoardHintsItalian[2] = {
	"Scegli un graffito.",
	"\310 questo che vuoi?"
};

// Address: 0x00227BF0
// Layout: stand-in (each table cast to the type it has)
char ** g_tagBoardHints[6] = {
	(char * *)g_tagBoardHintsJapanese,
	(char * *)g_tagBoardHintsEnglish,
	(char * *)g_tagBoardHintsFrench,
	(char * *)g_tagBoardHintsGerman,
	(char * *)g_tagBoardHintsSpanish,
	(char * *)g_tagBoardHintsItalian
};

// Address: 0x00227C08
char * saveHint_ja[3] = {
	"\225\333\221\266\202\267\202\351\217\352\217\212\202\360\221I\221\360\202\265\202\353",
	"\217\343\217\221\202\253\202\267\202\351\202\272",
	"\202\261\202\261\202\305\202\242\202\242\202\251\201H"
};

// Address: 0x00227C14
char * saveHint_en[3] = {
	"Pick a place to save.",
	"Overwrite? ",
	"Is this what ya want?"
};

// Address: 0x00227C20
char * saveHint_fr[3] = {
	"Place ta sauvegarde",
	"Tu veux \351craser ce fichier ?",
	"Tu veux vraiment ?"
};

// Address: 0x00227C2C
char * saveHint_de[3] = {
	"W\344hle einen Speicherplatz.",
	"\334berschreiben?",
	"Willste das?"
};

// Address: 0x00227C38
char * saveHint_es[3] = {
	"Escoge un lugar para guardar.",
	"\277Sobrescribir?",
	"\277Es \351ste el que quieres?"
};

// Address: 0x00227C44
char * saveHint_it[3] = {
	"Scegli dove vuoi salvare.",
	"Vuoi sovrascrivere?",
	"\310 questo che vuoi?"
};

// Address: 0x00227C50
// Layout: stand-in (each table cast to the type it has)
char ** g_saveHintTexts[6] = {
	(char * *)saveHint_ja,
	(char * *)saveHint_en,
	(char * *)saveHint_fr,
	(char * *)saveHint_de,
	(char * *)saveHint_es,
	(char * *)saveHint_it
};

// Address: 0x00227C68
char * entryHint_ja[16] = {
	"\203X\203v\203\214\201[",
	"\217\301\202\265\203S\203\200",
	"\203Y\201[\203\200",
	"\203X\203^\203\223\203v",
	"\225\266\216\232",
	"\221S\217\301\213\216",
	"\203Z\201[\203u",
	"\203K\203\214\201[\203W\202\311\202\340\202\307\202\351",
	"\203l\201[\203\200",
	"\203t\203H\203\223\203g\202\360\225\317\202\246\202\351",
	"\225\266\216\232\202\360\210\332\223\256",
	"\203T\203C\203Y\202\360\225\317\202\246\202\351",
	"\225\266\216\232\202\360\211\361\223]",
	"\203\214\203\223\203Y\202\360\225\317\202\246\202\351",
	"\203\202\203\210\203E\202\360\225\317\202\246\202\351",
	"\217\301\213\216"
};

// Address: 0x00227CA8
char * entryHint_en[16] = {
	"Spray",
	"Eraser",
	"Zoom In",
	"Stamp",
	"Lettering ",
	"Erase All ",
	"Save",
	"",
	"Lettering",
	"Fonts",
	"Move Letter",
	"Letter Size",
	"Turn Letters",
	"Change View",
	"Change Design",
	"Delete"
};

// Address: 0x00227CE8
char * entryHint_fr[16] = {
	"Bombe",
	"Gomme",
	"Loupe",
	"Tampon",
	"Lettres",
	"Tout effacer",
	"Sauvegarder",
	"",
	"Lettres",
	"Polices",
	"D\351placer lettre",
	"Taille lettre",
	"Tourner lettre",
	"Changer vue",
	"Changer style",
	"Effacer"
};

// Address: 0x00227D28
char * entryHint_de[16] = {
	"Spr\374hdose",
	"Farb-Entferner",
	"Hineinzoomen",
	"Stempel",
	"Buchstaben",
	"Alles l\366schen",
	"Speichern",
	"",
	"Buchstaben",
	"Schriftart",
	"Verschieben",
	"Gr\366\337e",
	"Drehen",
	"Ansicht \344ndern",
	"Design \344ndern",
	"L\366schen"
};

// Address: 0x00227D68
char * entryHint_es[16] = {
	"Spray",
	"Goma de borrar",
	"Acercarse",
	"Sello",
	"Letra",
	"Borrar todo",
	"Guardar",
	"",
	"Letra",
	"Fuente",
	"Mover letra",
	"Tama\361o de letra",
	"Girar letras",
	"Cambiar vista",
	"Cambiar dise\361o",
	"Borrar"
};

// Address: 0x00227DA8
char * entryHint_it[16] = {
	"Spray",
	"Cancellatore",
	"Zoom",
	"Timbro",
	"Lettere",
	"Cancella tutto",
	"Salva",
	"",
	"Lettere",
	"Carattere",
	"Sposta lettera",
	"Corpo lettera",
	"Ruota lettere",
	"Cambia visuale",
	"Cambia stile",
	"Cancella"
};

// Address: 0x00227DE8
char ** g_entryHintTexts[6] = {
	entryHint_ja,
	entryHint_en,
	entryHint_fr,
	entryHint_de,
	entryHint_es,
	entryHint_it
};

// Address: 0x00227E00
char * eraseWarning_ja[1] = {
	"\221S\225\224\217\301\202\246\202\277\202\334\202\244\202\257\202\307\202\242\202\242\202\314\202\251\202\242\201H"
};

// Address: 0x00227E04
char * eraseWarning_en[1] = {
	"It'll all get erased, yo..."
};

// Address: 0x00227E08
char * eraseWarning_fr[1] = {
	"Ca va tout effacer, mec\033$B!D\033(B"
};

// Address: 0x00227E0C
char * eraseWarning_de[1] = {
	"Hey, jetzt wird's gel\366scht\033$B!D\033(B"
};

// Address: 0x00227E10
char * eraseWarning_es[1] = {
	"Pues a borrarlo..."
};

// Address: 0x00227E14
char * eraseWarning_it[1] = {
	"Verr\340 cancellato tutto!"
};

// Address: 0x00227E18
char ** g_eraseWarningTexts[6] = {
	eraseWarning_ja,
	eraseWarning_en,
	eraseWarning_fr,
	eraseWarning_de,
	eraseWarning_es,
	eraseWarning_it
};

// Address: 0x00227E30
char * screenDescription_ja[18] = {
	"\225\373\214\374\203p\203b\203h\202\314\217\343\211\272\215\266\211E\202\305\220F\202\360\221I\221\360\201@\201@\215\266\203T\203\200\203X\203e\203B\203b\203N\202\305\203X\203v\203\214\201[\212\312\210\332\223\256\201@\201@\215\266\203g\203\212\203K\202\305\203X\203v\203\214\201[\202\314\221\276\202\263\220\330\202\350\202\251\202\246\201@\201@\211E\203g\203\212\203K\202\305\203X\203v\203\214\201[\202\267\202\351\201@\201@\201@\201@",
	"\215\266\203T\203\200\203X\203e\203B\203b\203N\202\305\203X\203^\203\223\203v\210\332\223\256\201@\201@\211E\203g\203\212\203K\202\305\203X\203^\203\223\203v\202\360\211\237\202\267\201@\201@\201@\201@\201@\201@\201@",
	"\215\266\203T\203\200\203X\203e\203B\203b\203N\202\305\217\301\202\265\203S\203\200\210\332\223\256\201@\201@\215\266\203g\203\212\203K\202\305\217\301\202\265\203S\203\200\202\314\221\345\202\253\202\263\220\330\202\350\202\251\202\246\201@\201@\211E\203g\203\212\203K\202\305\217\301\202\267\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\221I\221\360\201@\202`\202\305\214\210\222\350\201@\201@\201@\201@\201@\201@",
	"\221S\225\224\217\301\202\267\202\272\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"\202\261\202\314\212G\202\360\225\333\221\266\202\265\202\334\202\267\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"\225\373\214\374\203p\203b\203h\202\314\217\343\211\272\215\266\211E\202\305\221I\221\360\201@\202`\202\305\214\210\222\350\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\225\266\216\232\202\360\221I\221\360\201@\201@\215\266\203T\203\200\203X\203e\203B\203b\203N\202\314\217\343\211\272\202\305\203t\203H\203\223\203g\202\360\221I\221\360\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\225\266\216\232\202\360\221I\221\360\201@\201@\215\266\203T\203\200\203X\203e\203B\203b\203N\202\305\225\266\216\232\202\360\223\256\202\251\202\267\201@\201@\201@\201@\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\225\266\216\232\202\360\221I\221\360\201@\201@\215\266\203T\203\200\203X\203e\203B\203b\203N\202\305\225\266\216\232\202\314\221\345\202\253\202\263\202\360\225\317\202\246\202\351\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\225\266\216\232\202\360\221I\221\360\201@\201@\215\266\203T\203\200\203X\203e\203B\203b\203N\202\305\225\266\216\232\202\360\211\361\202\267\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\215\266\203T\203\200\203X\203e\203B\203b\203N\202\314\217\343\211\272\202\305\203\214\203\223\203Y\202\360\225\317\202\246\202\351\201@\201@\201@\201@\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\225\266\216\232\202\360\221I\221\360\201@\201@\215\266\203T\203\200\203X\203e\203B\203b\203N\202\314\217\343\211\272\202\305\203\202\203\210\203E\202\360\221I\221\360\201@\201@\201@\201@\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\225\266\216\232\202\360\221I\221\360\201@\202`\202\305\214\210\222\350\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"\225\373\214\374\203p\203b\203h\202\314\215\266\211E\202\305\213@\224\\\202\360\221I\221\360\201@\202`\202\305\214\210\222\350\201@\201@\201@\201@\201@\201@"
};

// Address: 0x00227E78
char * screenDescription_en[18] = {
	"Use the D-pad to change the color. You can also move the spray can around by using the left thumbstick. Pull the left trigger to adjust the thickness of the spray, and finally, use the right trigger to spray.\201@\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or lef to change the stamp. Move the stamp with the left thumbstick, and use the stamp by pulling the Right Trigger.\201@\201@\201@\201@\201@\201@\201@",
	"Move the eraser with the left thumbstick. Pulling the left trigger will change the size of the area you wish to erase, and pulling the right trigger will erase the area selected.\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or left to select, and press the A button to enter.\201@\201@\201@\201@\201@\201@\201@\201@",
	"You wanna erase this?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Save\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Using the D-pad to select, and press A to enter, and press the A button to enter.\201@\201@\201@\201@\201@\201@\201@",
	"Press right or left on the D-pad to select a letter, and move the left thumbstick up and down to change the font.\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or left to select the letter that you wish to move. Use the left thumbstick to move the letter.\201@\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or left to select a letter. Then, use the left thumbstick to change the size of the letter.\201@\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or left to select a letter. Then, use the left thumbstick to rotate the letter.\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"Adjust the viewing lens by moving the left thumbstick up and down.\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or left to select a letter. Then, move the left thumbstick up and down to change the design of the letter.\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"Using the D-pad, press right or left to select, and press the A button to enter.\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Using the D-pad, press right or left to change the individual settings. Then, press the A button to enter the settings.\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@\201@"
};

// Address: 0x00227EC0
char * screenDescription_fr[18] = {
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour changer la couleur. Tu peux aussi d\351placer la bombe avec le stick analogique gauche. Appuie sur la g\342chette gauche pour ajuster la taille du spray, et sur la g\342chette droite pour bomber.\201@\201@\201@",
	"D\351place le tampon avec le stick analogique gauche, et utilise le tampon  en appuyant sur la g\342chette droite.\201@\201@\201@\201@\201@\201@\201@\201@",
	"D\351place la gomme avec le stick analogique gauche. Appuie sur la g\342chette gauche pour ajuster la taille de la gomme, et sur la g\342chette droite pour effacer la zone s\351lectionn\351e.\201@\201@\201@\201@\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner, et sur la touche A pour valider.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Tu veux effacer \347a ?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Sauvegarder\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner, et sur la touche A pour valider.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner une lettre, et appuie en haut ou en bas sur le stick analogique gauche pour changer la police.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner la lettre, puis le stick analogique gauche pour la d\351placer.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner une lettre. Utilise ensuite le stick analogique gauche pour changer la taille de la lettre.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner une lettre. Utilise ensuite le stick analogique gauche pour faire tourner la lettre.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Ajuste le zoom en appuyant en haut et en bas sur le stick analogique gauche.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour s\351lectionner une lettre. Ensuite, appuie en haut ou en bas sur le stick analogique gauche pour changer le style des lettres.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Tout effacer ?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Appuie \340 droite ou \340 gauche sur le bouton multidirectionnel pour changer les param\350tres individuels. Appuie ensuite sur la touche A pour valider.\201@\201@\201@\201@\201@\201@\201@\201@"
};

// Address: 0x00227F08
char * screenDescription_de[18] = {
	"Dr\374cke Links oder Rechts auf dem Steuerkreuz, um die Farbe zu wechseln. Du kannst die Spr\374hdose mit dem linken Ministick bewegen. Dr\374cke den Schalter links, um die Spr\374hmenge einzustellen, und benutze den Schalter rechts, um zu spr\374hen.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Bewege den Stempel mit dem linken Ministick, und benutze ihn, indem du den Schalter rechts dr\374ckst.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Bewege den Farb-Entferner mit dem rechten Ministick. Durch Dr\374cken des Schalters links kannst du die Gr\366\337e des Bereichs einstellen, der gel\366scht werden soll, und mit dem Schalter rechts kannst du den ausgew\344hlten Bereich l\366schen.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz zum Ausw\344hlen, und dr\374cke die A-Taste zur Best\344tigung.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Willste das l\366schen?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Speichern\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz zum Ausw\344hlen, und dr\374cke die A-Taste zur Best\344tigung.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz, um einen Buchstaben auszuw\344hlen, und bewege den linken Ministick nach oben oder unten, um die Schriftart auszuw\344hlen.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz, um den Buchstaben auszuw\344hlen, der verschoben werden soll. Benutze zum Verschieben den linken Ministick.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz, um einen Buchstaben auszuw\344hlen. Benutze den linken Ministick, um die Buchstabengr\366\337e zu \344ndern.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz, um einen Buchstaben auszuw\344hlen. Benutze den linken Ministick, um den Buchstaben zu drehen.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Stelle den Zoom ein, indem du den linken Ministick nach oben oder unten bewegst.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz, um einen Buchstaben auszuw\344hlen, und bewege den linken Ministick nach oben oder unten, um das Design auszuw\344hlen.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Alles l\366schen?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Dr\374cke Rechts oder Links auf dem Steuerkreuz, um die jeweiligen Einstellungen zu ver\344ndern. Dr\374cke die A-Taste, um deine Auswahl zu best\344tigen.\201@\201@\201@\201@\201@\201@\201@\201@"
};

// Address: 0x00227F50
char * screenDescription_es[18] = {
	"Para cambiar el color, presiona el mando de direcci\363n a la derecha o a la izquierda. Mueve el spray con el stick anal\363gico izquierdo. Con el disparador izquierdo podr\341s regular la cantidad de pintura. Y, para terminar, usa el spray con el disparador derecho.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Mueve el sello con el stick anal\363gico izquierdo y tira del disparador derecho para utilizarlo.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Mueve la goma de borrar con el stick anal\363gico izquierdo. Utiliza el disparador izquierdo para modificar el tama\361o de la zona que quieres eliminar y b\363rrala con el disparador derecho.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Para seleccionar, presiona el mando de direcci\363n a la derecha o a la izquierda. Presiona el bot\363n A para entrar.\201@\201@\201@\201@\201@\201@\201@\201@",
	"\277Quieres borrar esto?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Guardar\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Para seleccionar, presiona el mando de direcci\363n a la derecha o a la izquierda. Presiona el bot\363n A para entrar.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Presiona el mando de direcci\363n a la derecha o a la izquierda para seleccionar una letra y mueve el stick anal\363gico izquierdo hacia arriba y abajo para cambiar la fuente.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Presiona el mando de direcci\363n a la derecha  o a la izquierda para seleccionar la letra que quieres mover. Mu\351vela con el stick anal\363gico izquierdo.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Presiona el mando de direcci\363n a la derecha  o a la izquierda para seleccionar una letra. Utiliza el stick anal\363gico izquierdo para cambiarle el tama\361o.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Presiona el mando de direcci\363n a la derecha o a la izquierda para seleccionar una letra. Utiliza el stick anal\363gico para girarla.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Mueve el stick anal\363gico izquierdo hacia arriba y hacia abajo para ajustar la lente.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Presiona el mando de direcci\363n a la derecha o a la izquierda para seleccionar una letra. Utiliza el stick anal\363gico izquierdo para cambiarle el dise\361o.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Presiona el mando de direcci\363n a la derecha o a la izquierda para seleccionar una letra. Presiona el bot\363n A para entrar.\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Para cambiar la configuraci\363n, presiona el mando de direcci\363n a la derecha o a la izquierda. Luego presiona el bot\363n A e introduce la nueva configuraci\363n.\201@\201@\201@\201@\201@\201@\201@\201@"
};

// Address: 0x00227F98
char * screenDescription_it[18] = {
	"Premi destra o sinistra sul tasto direzionale per cambiare il colore. Per spostare la bomboletta spray, usa la levetta sinistra. Premi il grilletto sinistro per regolare le dimensioni del getto di spray, e usa il grilletto destro per spruzzare.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Sposta il timbro con la levetta sinistra e usalo premendo il grilletto destro.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Sposta il cancellatore con la levetta sinistra: Premendo il grilletto sinistro puoi scegliere le dimensioni dell'area cancellata, mentre premendo il grilletto destro cancelli sul punto selezionato.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere, quindi premi A per confermare.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Vuoi cancellare qui?\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Salva\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere, quindi premi A per confermare.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere una lettera, quindi muovi la levetta sinistra in su e in gi\371 per cambiare il carattere.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere la lettera da spostare, quindi usa la levetta sinistra per spostarla.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere una lettera, quindi usa la levetta sinistra per cambiarne il corpo.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere una lettera, quindi usa la levetta sinistra per ruotarla.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Regola l'ingrandimento muovendo la levetta sinistra in su e in gi\371.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere una lettera, quindi muovi la levetta sinistra in su e in gi\371 per cambiarne lo stile.\201@\201@\201@\201@\201@\201@\201@\201@",
	"Premi destra o sinistra sul tasto direzionale per scegliere una lettera, quindi premi A per confermare.\201@\201@\201@\201@\201@\201@\201@\201@",
	"\201@",
	"Premi destra o sinistra sul tasto direzionale per cambiare le impostazioni, quindi premi A per confermarle.\201@\201@\201@\201@\201@\201@\201@\201@"
};

// Address: 0x00227FE0
char ** g_screenDescriptions[6] = {
	screenDescription_ja,
	screenDescription_en,
	screenDescription_fr,
	screenDescription_de,
	screenDescription_es,
	screenDescription_it
};

// The captions of the graffiti pages in each language (the sizes, the prompts), the last data of the object: their strings
// come out first, ahead of the keyboard help texts.
// Address: 0x00227FF8
char * pageCaptions_ja[9] = {
	"\202r\202r\203T\203C\203Y",
	"\202r\203T\203C\203Y",
	"\202l\203T\203C\203Y",
	"\202k\203T\203C\203Y",
	"\202w\202k\203T\203C\203Y",
	"\215\354\202\301\202\275\212G\202\251\202\347\221I\202\324",
	"",
	"\203\212\203X\203g\202\251\202\347\221I\221\360\202\265\202\353",
	"\202\261\202\352\202\305\202\242\202\242\202\251\201H"
};

// Address: 0x0022801C
char * pageCaptions_en[9] = {
	"SS sized graffiti",
	"S sized graffiti",
	"M sized graffiti",
	"L sized graffiti",
	"XL sized graffiti",
	"Select from custom art",
	"",
	"Pick something.",
	"Is this what ya want? "
};

// Address: 0x00228040
char * pageCaptions_fr[9] = {
	"Graf de taille XS",
	"Graf de taille S",
	"Graf de taille M",
	"Graf de taille L",
	"Graf de taille XL",
	"Select. Graf. Perso.",
	"",
	"Fais ton choix.",
	"Tu veux vraiment ?"
};

// Address: 0x00228064
char * pageCaptions_de[9] = {
	"Graffiti in Gr\366\337e XS",
	"Graffiti in Gr\366\337e S",
	"Graffiti in Gr\366\337e M",
	"Graffiti in Gr\366\337e L",
	"Graffiti in Gr\366\337e XL",
	"Benutzerdef. ausw\344hlen",
	"",
	"Such dir was aus.",
	"Willste das?"
};

// Address: 0x00228088
char * pageCaptions_es[9] = {
	"Graffiti tama\361o XS",
	"Graffiti tama\361o S",
	"Graffiti tama\361o M",
	"Graffiti tama\361o L",
	"Graffiti tama\361o XL",
	"Dise\361o personalizado",
	"",
	"Elige uno.",
	"\277Es \351ste el que quieres?"
};

// Address: 0x002280AC
// Layout: stand-in (the Italian captions split in two, the first held as an array of one DWORD)
DWORD pageCaptions_it_first[1] = {
	(DWORD)"Graffito minuscolo"
};

// Address: 0x002280B0
char * pageCaptions_it_rest[8] = {
	"Graffito piccolo",
	"Graffito medio",
	"Graffito grande",
	"Graffito enorme",
	"Scegli fra i disegni",
	"",
	"Scegli qualcosa.",
	"\310 questo che vuoi\?"
};

// Address: 0x002280D0
char ** g_pageCaptionRows[5] = {
	pageCaptions_ja,
	pageCaptions_en,
	pageCaptions_fr,
	pageCaptions_de,
	pageCaptions_es
};

// Address: 0x002280E4
// Layout: stand-in (the sixth row of g_pageCaptionRows held as an array of one DWORD behind it)
DWORD pageCaptions_it_row[1] = {
	(DWORD)pageCaptions_it_first
};
