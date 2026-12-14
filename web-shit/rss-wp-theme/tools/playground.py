"""Start a throwaway WordPress test site with the theme, using WordPress Playground.

Usage (from web-shit/rss-wp-theme):
    python tools/playground.py [--port 8765] [--no-content]

Then open http://127.0.0.1:8765/ in a browser. That page hands a "blueprint" to
playground.wordpress.net, which builds a complete WordPress site inside the
browser tab (nothing is uploaded to any server) with:
  - the theme from radioscouter-stockholm-theme/ installed and activated,
  - unless --no-content: a static front page, a news page, three test posts,
    an English page, a top menu with a "knapp" item and some Customizer values.
You are logged in as admin. Reload http://127.0.0.1:8765/ after editing the theme
to get a fresh site with the changes. Stop the server with Ctrl+C.

Why the detour via 127.0.0.1: Playground cannot download a blueprint from
localhost (browser private-network rules), but a page served from 127.0.0.1 can
pass the blueprint to Playground in the address instead.
"""
import argparse
import base64
import http.server
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
THEME = 'radioscouter-stockholm-theme'
SKIP = {'desktop.ini', '.ds_store', 'thumbs.db'}
TARGET = '/wordpress/wp-content/themes/' + THEME

LAUNCHER = """<!doctype html>
<meta charset="utf-8">
<title>Starting WordPress Playground</title>
<p>Building the blueprint and starting WordPress Playground&hellip;</p>
<script>
fetch('/blueprint.json', { cache: 'no-store' })
  .then(function (r) { return r.text(); })
  .then(function (j) { location.href = 'https://playground.wordpress.net/#' + encodeURIComponent(j); });
</script>
"""

SAMPLE_CONTENT = r"""<?php
require '/wordpress/wp-load.php';

update_option( 'blogname', 'RadioScouter i Stockholm - SCØUT' );
update_option( 'blogdescription', 'Testslogan' );

$cat = wp_insert_term( 'Nyheter', 'category' );
for ( $i = 1; $i <= 3; $i++ ) {
	wp_insert_post( array(
		'post_title'    => 'Testinlägg ' . $i,
		'post_content'  => '<!-- wp:paragraph --><p>Brödtext för testinlägg ' . $i . '.</p><!-- /wp:paragraph -->',
		'post_status'   => 'publish',
		'post_category' => array( $cat['term_id'] ),
		'post_date'     => gmdate( 'Y-m-d H:i:s', time() - $i * DAY_IN_SECONDS ),
	) );
}

$front = wp_insert_post( array( 'post_type' => 'page', 'post_status' => 'publish', 'post_title' => 'Start',
	'post_content' => '<!-- wp:heading --><h2 class="wp-block-heading">Om föreningen</h2><!-- /wp:heading --><!-- wp:paragraph --><p>Startsidans eget innehåll.</p><!-- /wp:paragraph -->' ) );
$news  = wp_insert_post( array( 'post_type' => 'page', 'post_status' => 'publish', 'post_title' => 'Nyheter' ) );
$en    = wp_insert_post( array( 'post_type' => 'page', 'post_status' => 'publish', 'post_title' => 'English',
	'post_content' => '<!-- wp:paragraph --><p>Information in English.</p><!-- /wp:paragraph -->' ) );
update_option( 'show_on_front', 'page' );
update_option( 'page_on_front', $front );
update_option( 'page_for_posts', $news );

$menu = wp_create_nav_menu( 'Toppmeny' );
wp_update_nav_menu_item( $menu, 0, array( 'menu-item-title' => 'Nyheter', 'menu-item-object' => 'page', 'menu-item-object-id' => $news, 'menu-item-type' => 'post_type', 'menu-item-status' => 'publish' ) );
wp_update_nav_menu_item( $menu, 0, array( 'menu-item-title' => 'English', 'menu-item-object' => 'page', 'menu-item-object-id' => $en, 'menu-item-type' => 'post_type', 'menu-item-status' => 'publish' ) );
wp_update_nav_menu_item( $menu, 0, array( 'menu-item-title' => 'Bli medlem', 'menu-item-url' => home_url( '/' ), 'menu-item-status' => 'publish', 'menu-item-classes' => 'knapp' ) );
set_theme_mod( 'nav_menu_locations', array( 'primary' => $menu ) );

$mods = array(
	'radioscouter_english_page'     => $en,
	'radioscouter_hero_badges'      => "Bricka ett\nBricka två",
	'radioscouter_hero_btn1_label'  => 'Knapp 1',
	'radioscouter_hero_btn1_url'    => '#',
	'radioscouter_info_1_label'     => 'Etikett 1',
	'radioscouter_info_1_value'     => 'Värde 1',
	'radioscouter_info_2_label'     => 'Etikett 2',
	'radioscouter_info_2_value'     => 'Värde 2',
	'radioscouter_contact_email'    => 'test@example.com',
	'radioscouter_contact_location' => 'Testort',
	'radioscouter_footer_rich_text' => "<h2>Rubrik</h2>\nText i sidfoten.",
	'radioscouter_social_instagram' => 'https://www.instagram.com/',
	'radioscouter_social_facebook'  => 'https://www.facebook.com/',
);
foreach ( $mods as $key => $value ) {
	set_theme_mod( $key, $value );
}
"""


def build_blueprint(with_content=True):
    """Blueprint that writes every theme file into Playground and activates the theme."""
    theme_dir = os.path.join(ROOT, THEME)
    files, dirs = [], set()
    for folder, subdirs, names in os.walk(theme_dir):
        subdirs.sort()
        for name in sorted(names):
            if name.lower() in SKIP or name.startswith('~$'):
                continue
            rel = os.path.relpath(os.path.join(folder, name), theme_dir).replace(os.sep, '/')
            files.append(rel)
            parent = os.path.dirname(rel)
            while parent:
                dirs.add(parent)
                parent = os.path.dirname(parent)

    steps = [{'step': 'mkdir', 'path': TARGET}]
    steps += [{'step': 'mkdir', 'path': TARGET + '/' + d} for d in sorted(dirs, key=len)]

    for rel in files:
        with open(os.path.join(theme_dir, rel), 'rb') as f:
            raw = f.read()
        try:
            steps.append({'step': 'writeFile', 'path': TARGET + '/' + rel, 'data': raw.decode('utf-8')})
        except UnicodeDecodeError:
            # Binary files (fonts, images) go in as base64 and are written by PHP.
            steps.append({'step': 'runPHP', 'code': "<?php file_put_contents('%s/%s', base64_decode('%s'));"
                          % (TARGET, rel, base64.b64encode(raw).decode('ascii'))})

    steps.append({'step': 'activateTheme', 'themeFolderName': THEME})
    if with_content:
        steps.append({'step': 'runPHP', 'code': SAMPLE_CONTENT})

    return {
        'landingPage': '/',
        'login': True,
        'preferredVersions': {'php': '8.3', 'wp': 'latest'},
        'steps': steps,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--port', type=int, default=8765)
    parser.add_argument('--no-content', action='store_true', help='only install the theme, no sample pages or posts')
    args = parser.parse_args()

    class Handler(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            if self.path.split('?')[0] == '/blueprint.json':
                body = json.dumps(build_blueprint(not args.no_content), ensure_ascii=False).encode('utf-8')
                ctype = 'application/json; charset=utf-8'
            elif self.path.split('?')[0] in ('/', '/index.html'):
                body, ctype = LAUNCHER.encode('utf-8'), 'text/html; charset=utf-8'
            else:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header('Content-Type', ctype)
            self.send_header('Cache-Control', 'no-store')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            # Write in chunks: one large write can stall on Windows sockets.
            for start in range(0, len(body), 65536):
                self.wfile.write(body[start:start + 65536])

        def log_message(self, fmt, *a):
            pass

    server = http.server.ThreadingHTTPServer(('127.0.0.1', args.port), Handler)
    print('Open http://127.0.0.1:%d/ in a browser to start a test site. Ctrl+C to stop.' % args.port)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == '__main__':
    main()
