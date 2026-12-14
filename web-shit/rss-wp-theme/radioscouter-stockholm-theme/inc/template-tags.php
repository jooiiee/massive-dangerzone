<?php
/**
 * Mallfunktioner som används i temats mallar.
 *
 * @package RadioScouter
 */

if ( ! defined( 'ABSPATH' ) ) {
	exit;
}

/**
 * Skriver ut logotypen (Anpassa → Webbplatsidentitet) som länk till startsidan.
 * Samma logotyp används i sidhuvudet och sidfoten, som båda är lila.
 * Utan uppladdad logotyp visas webbplatsens namn som text.
 *
 * @param string $context 'header' eller 'footer'.
 */
function radioscouter_site_logo( $context = 'header' ) {
	$name = get_bloginfo( 'name' );
	$id   = absint( get_theme_mod( 'custom_logo' ) );
	$logo = '';

	if ( $id && wp_attachment_is_image( $id ) ) {
		$logo = wp_get_attachment_image(
			$id,
			'radioscouter-logo',
			false,
			array(
				'class'    => 'rss-logo',
				'alt'      => $name,
				'sizes'    => '240px',
				'loading'  => 'header' === $context ? 'eager' : 'lazy',
				'decoding' => 'async',
			)
		);
	}

	printf(
		'<a href="%1$s" class="site-logo-link" rel="home">%2$s</a>',
		esc_url( home_url( '/' ) ),
		$logo ? $logo : '<span class="site-title">' . esc_html( $name ) . '</span>' // phpcs:ignore WordPress.Security.EscapeOutput -- byggd av wp_get_attachment_image().
	);
}

/**
 * Id för den engelska sidan (Anpassa → Sidhuvud), eller 0 om ingen publicerad sida är vald.
 *
 * @return int
 */
function radioscouter_english_page_id() {
	$page_id = absint( radioscouter_option( 'english_page' ) );

	return ( $page_id && 'publish' === get_post_status( $page_id ) ) ? $page_id : 0;
}

/**
 * Är den aktuella sidan den engelska sidan?
 *
 * @return bool
 */
function radioscouter_is_english_page() {
	$page_id = radioscouter_english_page_id();

	return $page_id && is_page( $page_id );
}

/**
 * Brittisk flagga (Union Jack) som SVG, i flaggans officiella proportioner 1:2.
 *
 * @return string
 */
function radioscouter_uk_flag_svg() {
	return '<svg class="flag-icon" viewBox="0 0 60 30" width="32" height="16" aria-hidden="true" focusable="false" xmlns="http://www.w3.org/2000/svg">'
		. '<clipPath id="rss-uk-flag-s"><path d="M0,0 v30 h60 v-30 z"/></clipPath>'
		. '<clipPath id="rss-uk-flag-t"><path d="M30,15 h30 v15 z v15 h-30 z h-30 v-15 z v-15 h30 z"/></clipPath>'
		. '<g clip-path="url(#rss-uk-flag-s)">'
		. '<path d="M0,0 v30 h60 v-30 z" fill="#012169"/>'
		. '<path d="M0,0 L60,30 M60,0 L0,30" stroke="#fff" stroke-width="6"/>'
		. '<path d="M0,0 L60,30 M60,0 L0,30" clip-path="url(#rss-uk-flag-t)" stroke="#C8102E" stroke-width="4"/>'
		. '<path d="M30,0 v30 M0,15 h60" stroke="#fff" stroke-width="10"/>'
		. '<path d="M30,0 v30 M0,15 h60" stroke="#C8102E" stroke-width="6"/>'
		. '</g></svg>';
}

/**
 * Flagglänken till den engelska sidan i sidhuvudet. Visas bara när en sida är vald.
 */
function radioscouter_language_link() {
	$page_id = radioscouter_english_page_id();

	if ( ! $page_id ) {
		return;
	}

	$label = trim( radioscouter_option( 'english_label' ) );
	$label = '' !== $label ? $label : get_the_title( $page_id );

	printf(
		'<a class="lang-link" href="%1$s" hreflang="en" aria-label="%2$s" title="%2$s"%3$s>%4$s</a>',
		esc_url( get_permalink( $page_id ) ),
		esc_attr( $label ),
		radioscouter_is_english_page() ? ' aria-current="page"' : '',
		radioscouter_uk_flag_svg() // phpcs:ignore WordPress.Security.EscapeOutput -- fast SVG från temat.
	);
}

/**
 * Länkar till sociala medier i sidfoten, med WordPress inbyggda enfärgade ikoner
 * (samma som blocket Sociala ikoner). Länkar som inte är ifyllda visas inte.
 */
function radioscouter_social_links() {
	$services = array(
		'instagram' => 'Instagram',
		'facebook'  => 'Facebook',
	);
	$items    = array();

	foreach ( $services as $service => $name ) {
		$url = trim( radioscouter_option( 'social_' . $service ) );

		if ( '' === $url ) {
			continue;
		}

		$icon = function_exists( 'block_core_social_link_get_icon' ) ? block_core_social_link_get_icon( $service ) : '';

		$items[] = sprintf(
			'<li><a class="social-link social-link--%1$s" href="%2$s" target="_blank" rel="noopener noreferrer" aria-label="%3$s">%4$s</a></li>',
			esc_attr( $service ),
			esc_url( $url ),
			esc_attr( $name ),
			$icon ? $icon : esc_html( $name ) // SVG från WordPress kärna.
		);
	}

	if ( $items ) {
		echo '<ul class="social-links">' . implode( '', $items ) . '</ul>'; // phpcs:ignore WordPress.Security.EscapeOutput -- byggt och escapat ovan.
	}
}

/**
 * Brickorna i toppsektionen: en bricka per rad.
 *
 * @return string[]
 */
function radioscouter_hero_badges() {
	$badges = array();

	foreach ( preg_split( '/\r\n|\r|\n/', radioscouter_option( 'hero_badges' ) ) as $line ) {
		$line = trim( $line );
		if ( '' !== $line ) {
			$badges[] = $line;
		}
	}

	return $badges;
}

/**
 * Knapparna i toppsektionen. En knapp visas bara när både text och länk är ifyllda.
 *
 * @return array[] Varje knapp: label, url, class.
 */
function radioscouter_hero_buttons() {
	$buttons = array();
	$classes = array(
		1 => 'btn-light',
		2 => 'btn-outline-light',
	);

	foreach ( $classes as $i => $class ) {
		$label = trim( radioscouter_option( "hero_btn{$i}_label" ) );
		$url   = trim( radioscouter_option( "hero_btn{$i}_url" ) );

		if ( '' !== $label && '' !== $url ) {
			$buttons[] = array(
				'label' => $label,
				'url'   => $url,
				'class' => $class,
			);
		}
	}

	return $buttons;
}

/**
 * Ifyllda infokort, med var sin profilfärg.
 *
 * @return array[] Varje kort: label, value, text, color.
 */
function radioscouter_info_cards() {
	$colors = array( 'purple', 'teal', 'green' );
	$cards  = array();

	for ( $i = 1; $i <= RADIOSCOUTER_INFO_CARDS; $i++ ) {
		$card = array(
			'label' => trim( radioscouter_option( "info_{$i}_label" ) ),
			'value' => trim( radioscouter_option( "info_{$i}_value" ) ),
			'text'  => trim( radioscouter_option( "info_{$i}_text" ) ),
			'color' => $colors[ ( $i - 1 ) % count( $colors ) ],
		);

		if ( '' !== $card['label'] || '' !== $card['value'] ) {
			$cards[] = $card;
		}
	}

	return $cards;
}

/**
 * En profilfärg per kategori. Standardkategorin blir lila, övriga fördelas
 * jämnt över färgerna så att samma kategori alltid får samma färg.
 *
 * @param WP_Term $term Kategori.
 * @return string Färgnamn: purple, teal, green eller rust.
 */
function radioscouter_category_color( $term ) {
	if ( (int) $term->term_id === (int) get_option( 'default_category' ) ) {
		return 'purple';
	}

	$colors = array( 'purple', 'teal', 'green', 'rust' );

	return $colors[ $term->term_id % count( $colors ) ];
}

/**
 * Inläggets första kategori, eller null.
 *
 * @return WP_Term|null
 */
function radioscouter_primary_category() {
	$categories = get_the_category();

	return $categories ? $categories[0] : null;
}

/**
 * Skriver ut kategorier som färgade brickor.
 *
 * @param bool $all  Alla kategorier (true) eller bara den första.
 * @param bool $link Länka till kategoriarkivet.
 */
function radioscouter_category_badges( $all = false, $link = false ) {
	$categories = get_the_category();

	if ( ! $categories ) {
		return;
	}

	if ( ! $all ) {
		$categories = array_slice( $categories, 0, 1 );
	}

	foreach ( $categories as $category ) {
		$class = 'post-category is-color-' . radioscouter_category_color( $category );

		if ( $link ) {
			printf(
				'<a class="%1$s" href="%2$s">%3$s</a>',
				esc_attr( $class ),
				esc_url( get_category_link( $category ) ),
				esc_html( $category->name )
			);
		} else {
			printf( '<span class="%1$s">%2$s</span>', esc_attr( $class ), esc_html( $category->name ) );
		}
	}
}

/**
 * Publiceringsdatum som <time>-element.
 */
function radioscouter_posted_on() {
	printf(
		'<time class="entry-date" datetime="%1$s">%2$s</time>',
		esc_attr( get_the_date( DATE_W3C ) ),
		esc_html( get_the_date() )
	);
}

/**
 * Länk till inläggssidan om en sådan är vald under Inställningar → Läsa.
 *
 * @return string
 */
function radioscouter_posts_page_url() {
	$page_id = (int) get_option( 'page_for_posts' );

	return $page_id ? (string) get_permalink( $page_id ) : '';
}

/**
 * Länken för kontaktknappen i infokorten: fältet "Kontaktknapp: länk" om det är
 * ifyllt (sida eller e-postadress), annars e-postadressen under Kontakt & sidfot.
 *
 * @return string Färdigt href-värde (redan escapat), eller tom sträng.
 */
function radioscouter_contact_button_href() {
	$target = trim( radioscouter_option( 'info_contact_url' ) );

	if ( '' === $target ) {
		$target = trim( radioscouter_option( 'contact_email' ) );
	}

	if ( '' === $target ) {
		return '';
	}

	if ( is_email( $target ) ) {
		return esc_attr( radioscouter_mailto( $target ) );
	}

	return esc_url( $target );
}

/**
 * href-värde för en e-postlänk, kodat mot spamrobotar.
 *
 * @param string $email E-postadress (redan sanerad av Customizern).
 * @return string
 */
function radioscouter_mailto( $email ) {
	return 'mailto:' . antispambot( sanitize_email( $email ) );
}

/**
 * Copyrightraden med {år} och {namn} utbytta.
 *
 * @return string
 */
function radioscouter_copyright() {
	return strtr(
		radioscouter_option( 'copyright' ),
		array(
			'{år}'   => wp_date( 'Y' ),
			'{namn}' => get_bloginfo( 'name' ),
		)
	);
}

/**
 * Sidnumrering för inläggslistor.
 */
function radioscouter_pagination() {
	the_posts_pagination(
		array(
			'mid_size'  => 1,
			'prev_text' => '&larr; ' . esc_html( radioscouter_option( 'pagination_prev' ) ),
			'next_text' => esc_html( radioscouter_option( 'pagination_next' ) ) . ' &rarr;',
		)
	);
}
