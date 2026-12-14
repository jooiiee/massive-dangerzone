<?php
/**
 * Startsidan
 *
 * Ordning: toppsektion → infokort → startsidans eget innehåll → nyheter.
 * Toppsektionen, infokorten och rubrikerna redigeras under
 * Utseende → Anpassa → RadioScouter-temat. Innehållet på den statiska
 * startsidan (Inställningar → Läsa) redigeras som en vanlig sida i
 * blockredigeraren.
 *
 * @package RadioScouter
 */

get_header();

$radioscouter_hero_title = radioscouter_option( 'hero_title' );
$radioscouter_hero_title = $radioscouter_hero_title ? $radioscouter_hero_title : get_bloginfo( 'name' );
$radioscouter_hero_text  = radioscouter_option( 'hero_text' );
$radioscouter_hero_text  = $radioscouter_hero_text ? $radioscouter_hero_text : get_bloginfo( 'description' );
$radioscouter_badges     = radioscouter_hero_badges();
$radioscouter_buttons    = radioscouter_hero_buttons();
$radioscouter_cards      = radioscouter_info_cards();
$radioscouter_contact_href = radioscouter_contact_button_href();
$radioscouter_contact    = radioscouter_option( 'info_contact_label' );
$radioscouter_posts_url  = radioscouter_posts_page_url();
?>

<main id="primary" class="site-main">

	<section class="hero-scout">
		<div class="hero-inner container">
			<?php if ( $radioscouter_badges ) : ?>
				<ul class="scout-badge-group">
					<?php foreach ( $radioscouter_badges as $radioscouter_badge ) : ?>
						<li class="scout-badge"><?php echo esc_html( $radioscouter_badge ); ?></li>
					<?php endforeach; ?>
				</ul>
			<?php endif; ?>

			<h1 class="hero-title"><?php echo esc_html( $radioscouter_hero_title ); ?></h1>

			<?php if ( $radioscouter_hero_text ) : ?>
				<p class="hero-subtitle"><?php echo nl2br( esc_html( $radioscouter_hero_text ) ); ?></p>
			<?php endif; ?>

			<?php if ( $radioscouter_buttons ) : ?>
				<div class="hero-actions">
					<?php foreach ( $radioscouter_buttons as $radioscouter_button ) : ?>
						<a class="btn <?php echo esc_attr( $radioscouter_button['class'] ); ?>" href="<?php echo esc_url( $radioscouter_button['url'] ); ?>"><?php echo esc_html( $radioscouter_button['label'] ); ?></a>
					<?php endforeach; ?>
				</div>
			<?php endif; ?>
		</div>
	</section>

	<?php if ( $radioscouter_cards ) : ?>
		<div class="info-strip container">
			<div class="info-strip-inner">
				<?php foreach ( $radioscouter_cards as $radioscouter_card ) : ?>
					<div class="info-card is-color-<?php echo esc_attr( $radioscouter_card['color'] ); ?>">
						<?php if ( $radioscouter_card['label'] ) : ?>
							<p class="info-card-label"><?php echo esc_html( $radioscouter_card['label'] ); ?></p>
						<?php endif; ?>
						<?php if ( $radioscouter_card['value'] ) : ?>
							<p class="info-card-value"><?php echo esc_html( $radioscouter_card['value'] ); ?></p>
						<?php endif; ?>
						<?php if ( $radioscouter_card['text'] ) : ?>
							<p class="info-card-text"><?php echo esc_html( $radioscouter_card['text'] ); ?></p>
						<?php endif; ?>
					</div>
				<?php endforeach; ?>

				<?php if ( $radioscouter_contact_href && $radioscouter_contact ) : ?>
					<div class="info-card-action">
						<a class="btn btn-primary" href="<?php echo $radioscouter_contact_href; // phpcs:ignore WordPress.Security.EscapeOutput -- escapad i radioscouter_contact_button_href(). ?>"><?php echo esc_html( $radioscouter_contact ); ?></a>
					</div>
				<?php endif; ?>
			</div>
		</div>
	<?php endif; ?>

	<?php
	// Innehållet på den statiska startsidan (Inställningar → Läsa), före nyheterna.
	if ( 'page' === get_option( 'show_on_front' ) ) :
		while ( have_posts() ) :
			the_post();

			if ( '' !== trim( get_the_content() ) ) :
				?>
				<section class="front-content container">
					<div class="entry-content">
						<?php the_content(); ?>
					</div>
				</section>
				<?php
			endif;
		endwhile;
	endif;
	?>

	<?php
	$radioscouter_recent = new WP_Query(
		array(
			'posts_per_page'      => 3,
			'ignore_sticky_posts' => true,
			'no_found_rows'       => true,
		)
	);

	if ( $radioscouter_recent->have_posts() ) :
		?>
		<section class="front-news container">
			<header class="section-header">
				<div>
					<?php if ( radioscouter_option( 'news_eyebrow' ) ) : ?>
						<p class="eyebrow"><?php echo esc_html( radioscouter_option( 'news_eyebrow' ) ); ?></p>
					<?php endif; ?>
					<?php if ( radioscouter_option( 'news_heading' ) ) : ?>
						<h2 class="section-title"><?php echo esc_html( radioscouter_option( 'news_heading' ) ); ?></h2>
					<?php endif; ?>
				</div>

				<?php if ( $radioscouter_posts_url && radioscouter_option( 'news_view_all' ) ) : ?>
					<a class="section-link" href="<?php echo esc_url( $radioscouter_posts_url ); ?>"><?php echo esc_html( radioscouter_option( 'news_view_all' ) ); ?> &rarr;</a>
				<?php endif; ?>
			</header>

			<div class="post-grid">
				<?php
				while ( $radioscouter_recent->have_posts() ) :
					$radioscouter_recent->the_post();
					get_template_part( 'template-parts/content', 'card', array( 'heading' => 'h3' ) );
				endwhile;
				wp_reset_postdata();
				?>
			</div>
		</section>
	<?php endif; ?>

</main>

<?php
get_footer();
