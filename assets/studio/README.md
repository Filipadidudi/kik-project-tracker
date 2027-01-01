# Studio pixel art

Images du « Visual pack 01 » fourni par KIK, copiées telles quelles (janvier 2027).
Les planches sources et la démo HTML restent dans le pack d'origine.

`scene.json` décrit la scène : ajouter un décor ou déplacer un instrument ne demande pas
de toucher au code. Rectangles en `[x, y, largeur, hauteur]` sur un canevas de 812 × 408,
calques du fond vers l'avant. Un clic joue la **première** note de la liste `notes`.

Différences avec le `scene.json` du pack :
- notes General MIDI manquantes ajoutées (52, 55, 59, percussions) ;
- woodblock positionné sur le tapis, pour le pad Percussion ;
- `gestures` : mouvement du batteur pour les sons sans sprite (clap, shaker, FX) ;
- `front` : contour de la main et de la baguette à redessiner devant la caisse claire ;
- la caisse claire alterne les poses `snare_right` et `snare_left` ;
- noms des décors intégrés, durées regroupées dans `animation`.

Au chargement, les sprites sont détourés net : sous 50 % d'opacité un pixel disparaît,
au-dessus il devient plein. Les PNG d'origine ont tous des bords et un voile
semi-transparents.
