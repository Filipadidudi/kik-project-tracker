#!/usr/bin/perl
# Retrouve les sons téléchargés récemment et en range une COPIE par instrument dans
# Musique/KIK SNARE/Sons. Les originaux ne sont jamais déplacés, renommés ni modifiés.
#
#   perl ranger-sons.pl                montre les sons jour par jour, puis demande
#   perl ranger-sons.pl --jours=2      sans question : les 2 jours les plus récents
#   perl ranger-sons.pl ~/Autre/Dossier      cherche ici plutôt qu'aux endroits habituels
use strict;
use warnings;
use File::Basename qw(basename dirname);
use File::Compare qw(compare);
use File::Find qw(find);
use File::Path qw(make_path);
use POSIX qw(strftime);
use Time::Local qw(timegm);

$| = 1;
my $home = $ENV{HOME} or die "Dossier personnel introuvable.\n";
my $target = "$home/Music/KIK SNARE/Sons";
my $max_seconds = 30; # Same limit as the plugin.

my ($days_wanted, @roots);
for (@ARGV) {
    if (/^--jours=(\d+)$/) { $days_wanted = $1 } else { push @roots, $_ }
}
my $uses_default_roots = !@roots;
@roots = ("$home/Splice", "$home/Documents/Splice", "$home/Music/Splice", "$home/Downloads") if $uses_default_roots;
@roots = grep { -d } @roots;
die "Aucun dossier où chercher.\n" unless @roots;

# ---- Classification by name: the file first, then the two folders above it.

my @types = ( # The first match wins.
    ['Open Hat',   qr/\b(open ?(hi ?)?hats?|hats? open|open ?hh|hh ?open|ohh?|ohats?)\b/],
    ['Closed Hat', qr/\b(hi ?hats?|hats?|hh|chh?|chats?)\b/],
    ['Rim',        qr/\b(rims?|rim ?shots?|side ?sticks?|cross ?sticks?)\b/],
    ['Clap',       qr/\b(claps?|snaps?|clp)\b/],
    ['Snare',      qr/\b(snares?|snr|sd)\b/],
    ['Kick',       qr/\b(kicks?|kik|bd|bass ?drums?)\b/],
    ['Tom',        qr/\b(toms?)\b/],
    ['Ride',       qr/\b(rides?)\b/],
    ['Crash',      qr/\b(crash(es)?|splash(es)?|china|cymbals?)\b/],
    ['Shaker',     qr/\b(shakers?|shakes?|maracas?|cabasa)\b/],
    ['Tambourine', qr/\b(tambourines?|tambo?s?)\b/],
    ['Percussion', qr/\b(percs?|percussions?|congas?|bongos?|cow ?bells?|claves?|wood ?blocks?|timbales?|triangles?|djembes?|guiros?|agogos?|cajons?)\b/],
    ['FX',         qr/\b(fx|sfx|risers?|impacts?|sweeps?|down ?lifters?|up ?lifters?|noises?|vinyl|foley|textures?)\b/],
);
my $melodic = qr/\b(guitars?|gtr|bass(?! ?drum)|synths?|vocals?|vox|pianos?|keys|chords?|pads?|leads?|plucks?|strings?|brass|organs?|melod(y|ies|ic))\b/;
my $drums = qr/\b(drums?|beats?|breaks?|tops?|grooves?|fills?)\b/;

sub words {
    my $text = shift;
    $text =~ s/([a-z])([A-Z])/$1 $2/g;
    $text =~ s/([A-Za-z])(\d)/$1 $2/g;
    $text =~ s/(\d)([A-Za-z])/$1 $2/g;
    $text = lc $text;
    $text =~ s/[^a-z0-9]+/ /g;
    return $text;
}

sub type_of { my $text = shift; for (@types) { return $_->[0] if $text =~ $_->[1] } return }

sub classify {
    my ($path, $root) = @_;
    (my $name = basename($path)) =~ s/\.[^.]+$//;
    $name = words($name);
    my $inside = length($path) > length($root) ? substr(dirname($path), length($root)) : '';
    my @parents = grep { length } split m{/}, $inside;
    @parents = @parents[-2 .. -1] if @parents > 2;
    @parents = map { words($_) } reverse @parents; # Closest first.
    my $everything = join ' ', $name, @parents;

    if ($everything =~ /\bloops?\b/ || $name =~ /\b\d{2,3} bpm\b/ || $name =~ /\bfills?\b/) {
        my $is_drums = type_of($name) || $name =~ $drums || ($name !~ $melodic && $everything =~ $drums);
        return $is_drums ? 'Loops' : undef;
    }

    my $type = type_of($name);
    return $type if $type;
    return if $name =~ $melodic;
    for (@parents) { $type = type_of($_); return $type if $type }
    return;
}

# ---- Search

my (%root_of, @zips);
for my $root (@roots) {
    (my $clean = $root) =~ s{/+$}{};
    find({ no_chdir => 1, preprocess => sub {
        # Live projects hold recordings and songs, not downloads.
        grep { !/^\./ && !/ Project$/ && !/\.app$/ && "$File::Find::dir/$_" ne $target } @_;
    }, wanted => sub {
        return if -l $_ || !-f _;
        if (/\.(wav|aiff?|flac)$/i)                    { $root_of{$_} = $clean }
        elsif (/\.zip$/i && !/KIK-SNARE/)              { push @zips, $_ }
    } }, $clean);
}

my @files = sort keys %root_of;
print "\nDossiers parcourus :\n", map({ "  $_\n" } @roots);
print "Dossier Splice introuvable aux endroits habituels. Ajoute son chemin à la fin de la commande.\n"
    if $uses_default_roots && !grep { m{/Splice$} } @roots;
if (@zips) {
    @zips = sort { (stat $b)[10] <=> (stat $a)[10] } @zips;
    print "\n", scalar(@zips), " fichier(s) .zip : leur contenu n'est pas pris en compte. Double-clique dessus pour décompresser les packs, par exemple :\n";
    print "  ", basename($_), "\n" for grep { defined } @zips[0 .. 4];
}
if (!@files) { print "\nAucun son trouvé.\n"; exit 1 }

# ---- When each file arrived. macOS keeps an "added" date; unzipped files carry the
#      dates of their author, so the usual creation date cannot be trusted.

my %arrived;
$arrived{$_} = (stat $_)[10] for @files;
if (-x '/usr/bin/mdls' || $ENV{KIK_TEST_MDLS}) {
    my @left = @files;
    while (my @batch = splice @left, 0, 200) {
        open my $pipe, '-|', 'mdls', '-raw', '-name', 'kMDItemDateAdded', @batch or last;
        my $output = do { local $/; <$pipe> };
        close $pipe;
        my @dates = split /\0/, defined $output ? $output : '', -1;
        pop @dates if @dates && $dates[-1] eq '';
        next unless @dates == @batch;
        for my $i (0 .. $#batch) {
            $arrived{$batch[$i]} = timegm($6, $5, $4, $3, $2 - 1, $1)
                if $dates[$i] =~ /^(\d{4})-(\d\d)-(\d\d) (\d\d):(\d\d):(\d\d) \+0000/;
        }
    }
}

my %per_day;
push @{ $per_day{ strftime('%Y-%m-%d', localtime $arrived{$_}) } }, $_ for @files;
my @days = reverse sort keys %per_day;

print "\nSons trouvés, du plus récent au plus ancien :\n";
for my $i (0 .. ($#days < 11 ? $#days : 11)) {
    my ($y, $m, $d) = split /-/, $days[$i];
    my %packs;
    for my $file (@{ $per_day{$days[$i]} }) {
        my @path = split m{/}, substr($file, length($root_of{$file}) + 1);
        shift @path while @path > 2 && $path[0] =~ /^(sounds|packs|samples|splice)$/i;
        $packs{ @path > 1 ? $path[0] : '(fichiers seuls)' }++;
    }
    my @names = sort { $packs{$b} <=> $packs{$a} || $a cmp $b } keys %packs;
    my $shown = join ', ', grep { defined } @names[0 .. 2];
    $shown .= ', ...' if @names > 3;
    printf "  %2d)  %s/%s/%s   %5d son(s)   %s\n", $i + 1, $d, $m, $y, scalar @{ $per_day{$days[$i]} }, $shown;
}
print "  (et ", @days - 12, " jour(s) plus ancien(s))\n" if @days > 12;

if (!defined $days_wanted) {
    open my $keyboard, '<', '/dev/tty' or die "\nRien n'a été copié : ajoute --jours=1.\n";
    print "\nJusqu'à quel numéro je prends ? (1 = la ligne 1 seulement, 3 = les lignes 1 à 3, 0 = rien) : ";
    my $answer = <$keyboard>;
    $days_wanted = defined $answer && $answer =~ /^\s*(\d+)\s*$/ ? $1 : 0;
}
if (!$days_wanted) { print "Rien n'a été copié.\n"; exit 0 }
$days_wanted = @days if $days_wanted > @days;

# ---- Copy

sub too_long {
    my $file = shift;
    return 0 unless -x '/usr/bin/afinfo';
    open my $pipe, '-|', '/bin/sh', '-c', 'exec /usr/bin/afinfo "$1" 2>/dev/null', 'sh', $file or return 0;
    my $text = do { local $/; <$pipe> };
    close $pipe;
    return defined $text && $text =~ /estimated duration: ([\d.]+)/ && $1 > $max_seconds;
}

sub copy_into { # Returns 1 when copied, 0 when already there. Never overwrites.
    my ($file, $folder) = @_;
    make_path($folder);
    my ($name, $extension) = basename($file) =~ /^(.*)(\.[^.]+)$/;
    my $copy = "$folder/$name$extension";
    for (my $n = 2; -e $copy; $n++) {
        return 0 if -s $copy == -s $file && compare($copy, $file) == 0;
        $copy = "$folder/$name $n$extension";
    }
    my $partial = "$folder/.copie-en-cours";
    # On a Mac, -c shares the data with the original: the copy takes no space.
    my $done = $^O eq 'darwin' && system('/bin/sh', '-c', 'exec cp -c "$1" "$2" 2>/dev/null', 'sh', $file, $partial) == 0;
    $done ||= system('cp', $file, $partial) == 0;
    die "Copie impossible : $file\n" unless $done && -s $partial == -s $file && rename $partial, $copy;
    return 1;
}

my (%copied, %already, @unknown, @long);
print "\nCopie en cours...\n";
for my $file (map { @{ $per_day{$_} } } @days[0 .. $days_wanted - 1]) {
    my $type = classify($file, $root_of{$file});
    if (!$type)           { push @unknown, $file; next }
    if (too_long($file))  { push @long, $file; next }
    copy_into($file, "$target/$type") ? $copied{$type}++ : $already{$type}++;
}

print "\nRangé dans $target :\n";
for my $type ((map { $_->[0] } @types), 'Loops') {
    next unless $copied{$type} || $already{$type};
    printf "  %-11s %4d nouveau(x)%s\n", $type, $copied{$type} || 0, $already{$type} ? ", $already{$type} déjà là" : '';
}
print "  rien de reconnu comme batterie\n" unless %copied || %already;
print "\n", scalar(@long), " son(s) de plus de $max_seconds s laissé(s) de côté.\n" if @long;
if (@unknown) {
    print "\n", scalar(@unknown), " son(s) non reconnu(s) d'après leur nom (souvent guitare, synthé, voix), non copié(s) :\n";
    print "  ", basename($_), "\n" for grep { defined } @unknown[0 .. 14];
    print "  ...\n" if @unknown > 15;
}
print "\nTerminé. Les originaux n'ont pas bougé.\n";
