# Studio pixel art

Images du « Visual pack 01 » et de l'« extension de poses V2 » fournis par KIK, copiées telles quelles (janvier 2027).
Les planches sources et la démo HTML restent dans le pack d'origine.

`scene.json` décrit la scène : ajouter un décor ou déplacer un instrument ne demande pas
de toucher au code. Rectangles en `[x, y, largeur, hauteur]` sur un canevas de 812 × 408,
calques du fond vers l'avant. Un clic joue la **première** note de la liste `notes`.

Différences avec le `scene.json` du pack :
- notes General MIDI manquantes ajoutées (52, 55, 59, percussions) ;
- woodblock positionné sur le tapis, pour le pad Percussion ;
- `heldMs` : durée pendant laquelle un objet est dans les mains du batteur, donc absent
  du tapis (tambourin, woodblock, pad FX, shaker) ;
- le clap est joué par le batteur lui-même : sa note est sur le calque `avatar` ;
- tom aigu déplacé à x = 478, comme conseillé par l'extension V2 ;
- `front` : zone de la pose à redessiner devant la caisse claire et les toms ;
- la caisse claire alterne les poses `snare_right` et `snare_left` ;
- noms des décors intégrés, durées regroupées dans `animation`.

Au chargement, les sprites sont détourés net : sous 50 % d'opacité un pixel disparaît,
au-dessus il devient plein. Les PNG d'origine ont tous des bords et un voile
semi-transparents.
